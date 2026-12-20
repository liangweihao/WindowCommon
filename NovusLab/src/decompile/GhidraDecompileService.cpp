#include "decompile/GhidraDecompileService.h"

#include "libdecomp.hh"
#include "sleigh_arch.hh"
#include "loadimage.hh"
#include "database.hh"
#include "funcdata.hh"
#include "printlanguage.hh"

#include <algorithm>
#include <cctype>
#include <cstring>
#include <fstream>
#include <inttypes.h>
#include <memory>
#include <mutex>
#include <sstream>

using namespace ghidra;

namespace {

std::mutex gLibMu;
bool gLibReady = false;
std::string gSpecDir;

std::string HexAddress(uint64_t value) {
  char text[32];
  sprintf_s(text, "%" PRIX64, value);
  return text;
}

std::string ToIdentifier(const std::string& label) {
  std::string name;
  for (char ch : label) {
    if (std::isalnum(static_cast<unsigned char>(ch)) || ch == '_')
      name.push_back(ch);
    else if (!name.empty() && name.back() != '_')
      name.push_back('_');
  }
  while (!name.empty() && name.back() == '_') name.pop_back();
  if (name.empty() || std::isdigit(static_cast<unsigned char>(name[0]))) name = "f_" + name;
  return name;
}

const GhidraLiveHooks* gActiveHooks = nullptr;

class LiveLoadImage : public LoadImage {
 public:
  LiveLoadImage() : LoadImage("debuggee") {}
  AddrSpace* space = nullptr;

  void loadFill(uint1* ptr, int4 size, const Address& addr) override {
    std::memset(ptr, 0, static_cast<size_t>(size));
    if (!gActiveHooks || !gActiveHooks->loadFill) return;
    uint64_t address = addr.getOffset();
    int4 done = 0;
    while (done < size) {
      const uint64_t pageEnd = (address + 0x1000) & ~uint64_t{0xFFF};
      const int4 chunk =
          static_cast<int4>(std::min<uint64_t>(static_cast<uint64_t>(size - done), pageEnd - address));
      gActiveHooks->loadFill(address, ptr + done, static_cast<size_t>(chunk));
      done += chunk;
      address += static_cast<uint64_t>(chunk);
    }
  }

  void getReadonly(RangeList& list) const override {
    if (!space || !gActiveHooks || !gActiveHooks->collectReadonly) return;
    std::vector<std::pair<uint64_t, uint64_t>> ranges;
    gActiveHooks->collectReadonly(&ranges);
    for (const auto& r : ranges) {
      if (r.second >= r.first) list.insertRange(space, r.first, r.second);
    }
  }

  string getArchType() const override {
    if (gActiveHooks && gActiveHooks->bits == 32) return "x86:LE:32:default:windows";
    return "x86:LE:64:default:windows";
  }

  void adjustVma(long) override {}
};

class LiveScope : public ScopeInternal {
 public:
  explicit LiveScope(Architecture* glb) : ScopeInternal(0, "", glb) {}

  Funcdata* findFunction(const Address& addr) const override {
    Funcdata* fd = ScopeInternal::findFunction(addr);
    if (fd || addr.getSpace() != glb->getDefaultCodeSpace()) return fd;
    if (!gActiveHooks || !gActiveHooks->nameAt) return nullptr;
    const std::string raw = gActiveHooks->nameAt(addr.getOffset());
    if (raw.empty()) return nullptr;
    const std::string name = ToIdentifier(raw);
    auto* self = const_cast<LiveScope*>(this);
    return self->addFunction(addr, makeNameUnique(name))->getFunction();
  }
};

class LiveArchitecture : public SleighArchitecture {
 public:
  LiveArchitecture(const std::string& target, std::ostream* errors)
      : SleighArchitecture("", target, errors) {}

 protected:
  void buildLoader(DocumentStorage&) override {
    collectSpecFiles(*errorstream);
    loader = new LiveLoadImage();
  }

  void resolveArchitecture() override {
    archid = getTarget();
    SleighArchitecture::resolveArchitecture();
  }

  void postSpecFile() override {
    Architecture::postSpecFile();
    static_cast<LiveLoadImage*>(loader)->space = getDefaultCodeSpace();
  }

  Scope* buildDatabase(DocumentStorage&) override {
    symboltab = new Database(this, true);
    Scope* global = new LiveScope(this);
    symboltab->attachScope(global, nullptr);
    return global;
  }
};

std::string Annotate(const std::string& text, const GhidraLiveHooks& hooks) {
  std::string out;
  out.reserve(text.size() + 64);
  std::istringstream in(text);
  std::string line;
  while (std::getline(in, line)) {
    std::string notes;
    // int3 / __debugbreak：Ghidra 常打成 swi(3) + 间接 call
    if (line.find("swi(3)") != std::string::npos) {
      if (notes.find("__debugbreak") == std::string::npos)
        notes = "__debugbreak / int3";
    }
    if (hooks.stringAt || hooks.nameAt) {
      for (size_t i = 0; i + 2 < line.size(); ++i) {
        if (line[i] != '0' || line[i + 1] != 'x') continue;
        if (i > 0 && (std::isalnum(static_cast<unsigned char>(line[i - 1])) || line[i - 1] == '_'))
          continue;
        size_t j = i + 2;
        while (j < line.size() && std::isxdigit(static_cast<unsigned char>(line[j]))) ++j;
        const size_t digits = j - i - 2;
        if (digits < 5 || digits > 16) continue;
        uint64_t value = 0;
        try {
          value = std::stoull(line.substr(i + 2, digits), nullptr, 16);
        } catch (...) {
          continue;
        }
        std::string note;
        if (hooks.stringAt) note = hooks.stringAt(value);
        if (note.empty() && hooks.nameAt) {
          const std::string n = hooks.nameAt(value);
          if (!n.empty()) note = ToIdentifier(n);
        }
        if (!note.empty() && notes.find(note) == std::string::npos)
          notes += (notes.empty() ? "" : ", ") + note;
        i = j;
      }
    }
    out += line;
    if (!notes.empty()) out += " /* " + notes + " */";
    out += "\n";
  }
  return out;
}

}  // namespace

bool GhidraDecompileService::ensureLibrary(const std::string& specDir, std::string* errorOut) {
  std::lock_guard<std::mutex> lock(gLibMu);
  if (gLibReady && gSpecDir == specDir) return true;
  try {
    std::vector<std::string> paths = {specDir};
    startDecompilerLibrary(paths);
    const std::string probe = specDir + "\\x86.ldefs";
    std::ifstream probeFile(probe);
    if (!probeFile.good()) {
      if (errorOut) *errorOut = "sleigh specs missing: " + probe;
      gLibReady = false;
      return false;
    }
    gSpecDir = specDir;
    gLibReady = true;
    return true;
  } catch (const LowlevelError& e) {
    if (errorOut) *errorOut = e.explain;
    gLibReady = false;
    return false;
  } catch (const std::exception& e) {
    if (errorOut) *errorOut = e.what();
    gLibReady = false;
    return false;
  }
}

bool GhidraDecompileService::isReady() {
  std::lock_guard<std::mutex> lock(gLibMu);
  return gLibReady;
}

bool GhidraDecompileService::decompile(uint64_t entry, const GhidraLiveHooks& hooks,
                                       std::string* textOut, std::string* nameOut,
                                       std::string* errorOut) {
  if (textOut) textOut->clear();
  if (nameOut) nameOut->clear();
  if (errorOut) errorOut->clear();
  if (!textOut) {
    if (errorOut) *errorOut = "textOut null";
    return false;
  }
  if (!isReady()) {
    if (errorOut) *errorOut = "Ghidra decompiler library not ready";
    return false;
  }
  if (!hooks.loadFill) {
    if (errorOut) *errorOut = "loadFill hook missing";
    return false;
  }

  std::ostringstream errors;
  gActiveHooks = &hooks;
  try {
    const std::string target =
        hooks.bits == 32 ? "x86:LE:32:default:windows" : "x86:LE:64:default:windows";
    auto arch = std::make_unique<LiveArchitecture>(target, &errors);
    DocumentStorage store;
    arch->init(store);
    arch->readonlypropagate = true;

    Address entryAddr(arch->getDefaultCodeSpace(), entry);
    std::string name;
    if (hooks.nameAt) {
      const std::string raw = hooks.nameAt(entry);
      if (!raw.empty()) name = ToIdentifier(raw);
    }
    if (name.empty()) name = "sub_" + HexAddress(entry);
    if (nameOut) *nameOut = name;

    Scope* global = arch->symboltab->getGlobalScope();
    Funcdata* fd = global->findFunction(entryAddr);
    if (fd)
      name = fd->getName();
    else
      fd = global->addFunction(entryAddr, name)->getFunction();
    if (nameOut) *nameOut = name;

    fd->followFlow(Address(entryAddr.getSpace(), 0),
                   Address(entryAddr.getSpace(), entryAddr.getSpace()->getHighest()));
    if (fd->hasNoCode()) {
      if (errorOut) *errorOut = "no code at " + HexAddress(entry);
      gActiveHooks = nullptr;
      return false;
    }

    auto action = arch->allacts.getCurrent();
    action->reset(*fd);
    const int4 result = action->perform(*fd);
    if (result < 0) {
      std::ostringstream state;
      action->printState(state);
      if (errorOut) *errorOut = "decompiler stopped: " + state.str();
      gActiveHooks = nullptr;
      return false;
    }

    std::ostringstream out;
    arch->print->setOutputStream(&out);
    arch->print->docFunction(fd);
    *textOut = Annotate(out.str(), hooks);
    gActiveHooks = nullptr;
    return true;
  } catch (const LowlevelError& e) {
    if (errorOut) {
      *errorOut = e.explain;
      if (!errors.str().empty()) *errorOut += " (" + errors.str() + ")";
    }
  } catch (const std::exception& e) {
    if (errorOut) {
      *errorOut = e.what();
      if (!errors.str().empty()) *errorOut += " (" + errors.str() + ")";
    }
  }
  gActiveHooks = nullptr;
  return false;
}

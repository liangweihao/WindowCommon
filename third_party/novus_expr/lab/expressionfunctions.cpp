#include "expressionfunctions.h"

#include "nl_expr_dis.h"
#include "nl_expr_mod.h"
#include "stringutils.h"

#include <cstring>
#include <intrin.h>

std::unordered_map<String, ExpressionFunctions::Function> ExpressionFunctions::mFunctions;

void ExpressionFunctions::Init() {
  mFunctions.clear();

  auto num0 = [](duint (*fn)()) {
    return [fn](ExpressionValue* result, int /*argc*/, const ExpressionValue* /*argv*/,
                void* /*userdata*/) -> bool {
      result->type = ValueTypeNumber;
      result->number = fn();
      return true;
    };
  };
  auto num1 = [](duint (*fn)(duint)) {
    return [fn](ExpressionValue* result, int argc, const ExpressionValue* argv,
                void* /*userdata*/) -> bool {
      if (argc < 1 || argv[0].type != ValueTypeNumber) return false;
      result->type = ValueTypeNumber;
      result->number = fn(argv[0].number);
      return true;
    };
  };

  // D64 ★A：薄 mod.*
  Register("mod.main,mod.mainbase", ValueTypeNumber, {}, num0(&NlModMainBase));
  Register("mod.base", ValueTypeNumber, {ValueTypeNumber}, num1(&NlModBaseFromAddr));
  Register("mod.size", ValueTypeNumber, {ValueTypeNumber}, num1(&NlModSizeFromAddr));
  Register(
      "mod.fromname", ValueTypeNumber, {ValueTypeString},
      [](ExpressionValue* result, int argc, const ExpressionValue* argv, void*) -> bool {
        if (argc < 1 || argv[0].type != ValueTypeString || !argv[0].string.ptr) return false;
        result->type = ValueTypeNumber;
        result->number = NlModBaseFromName(argv[0].string.ptr);
        return true;
      });

  // D82 ★A：位运算薄集 + mem.valid（【NovusDbg】exprfunc 子集）
  Register(
      "bswap", ValueTypeNumber, {ValueTypeNumber},
      [](ExpressionValue* result, int argc, const ExpressionValue* argv, void*) -> bool {
        if (argc < 1 || argv[0].type != ValueTypeNumber) return false;
        const duint v = argv[0].number;
        result->type = ValueTypeNumber;
#if defined(_WIN64)
        result->number = _byteswap_uint64(v);
#else
        result->number = _byteswap_ulong(static_cast<unsigned long>(v));
#endif
        return true;
      });
  Register(
      "hibyte", ValueTypeNumber, {ValueTypeNumber},
      [](ExpressionValue* result, int argc, const ExpressionValue* argv, void*) -> bool {
        if (argc < 1 || argv[0].type != ValueTypeNumber) return false;
        result->type = ValueTypeNumber;
        result->number = (argv[0].number >> 8) & 0xFFull;
        return true;
      });
  Register(
      "lobyte", ValueTypeNumber, {ValueTypeNumber},
      [](ExpressionValue* result, int argc, const ExpressionValue* argv, void*) -> bool {
        if (argc < 1 || argv[0].type != ValueTypeNumber) return false;
        result->type = ValueTypeNumber;
        result->number = argv[0].number & 0xFFull;
        return true;
      });
  Register(
      "hiword", ValueTypeNumber, {ValueTypeNumber},
      [](ExpressionValue* result, int argc, const ExpressionValue* argv, void*) -> bool {
        if (argc < 1 || argv[0].type != ValueTypeNumber) return false;
        result->type = ValueTypeNumber;
        result->number = (argv[0].number >> 16) & 0xFFFFull;
        return true;
      });
  Register(
      "loword", ValueTypeNumber, {ValueTypeNumber},
      [](ExpressionValue* result, int argc, const ExpressionValue* argv, void*) -> bool {
        if (argc < 1 || argv[0].type != ValueTypeNumber) return false;
        result->type = ValueTypeNumber;
        result->number = argv[0].number & 0xFFFFull;
        return true;
      });
  Register("mem.valid", ValueTypeNumber, {ValueTypeNumber}, num1(&NlMemValid));
  // D87 ★A：按宽度读（【NovusDbg】mem.* 子集）
  Register("mem.byte", ValueTypeNumber, {ValueTypeNumber}, num1(&NlMemByte));
  Register("mem.word", ValueTypeNumber, {ValueTypeNumber}, num1(&NlMemWord));
  Register("mem.dword", ValueTypeNumber, {ValueTypeNumber}, num1(&NlMemDword));
  Register("mem.qword", ValueTypeNumber, {ValueTypeNumber}, num1(&NlMemQword));
  // D90 ★A：字符串读
  auto memStr = [](String (*fn)(duint, duint)) {
    return [fn](ExpressionValue* result, int argc, const ExpressionValue* argv,
                void* /*userdata*/) -> bool {
      if (argc < 1 || argv[0].type != ValueTypeNumber) return false;
      duint maxLen = 0;
      if (argc >= 2) {
        if (argv[1].type != ValueTypeNumber) return false;
        maxLen = argv[1].number;
      }
      const String s = fn(argv[0].number, maxLen);
      char* buf = static_cast<char*>(BridgeAlloc(s.size() + 1));
      if (!buf) return false;
      std::memcpy(buf, s.c_str(), s.size() + 1);
      result->type = ValueTypeString;
      result->number = 0;
      result->string.ptr = buf;
      result->string.isOwner = true;
      return true;
    };
  };
  Register("mem.readstring", ValueTypeString, {ValueTypeNumber, ValueTypeOptionalNumber},
           memStr(&NlMemReadString));
  Register("mem.utf16", ValueTypeString, {ValueTypeNumber, ValueTypeOptionalNumber},
           memStr(&NlMemUtf16));
  // D92 ★B：写串
  auto memWriteStr = [](duint (*fn)(duint, const char*)) {
    return [fn](ExpressionValue* result, int argc, const ExpressionValue* argv,
                void*) -> bool {
      if (argc < 2 || argv[0].type != ValueTypeNumber || argv[1].type != ValueTypeString ||
          !argv[1].string.ptr)
        return false;
      result->type = ValueTypeNumber;
      result->number = fn(argv[0].number, argv[1].string.ptr);
      return true;
    };
  };
  Register("mem.writestring", ValueTypeNumber, {ValueTypeNumber, ValueTypeString},
           memWriteStr(&NlMemWriteString));
  Register("mem.writeutf16", ValueTypeNumber, {ValueTypeNumber, ValueTypeString},
           memWriteStr(&NlMemWriteUtf16));
  // D97 ★A：按宽写数值
  auto memWriteNum = [](duint (*fn)(duint, duint)) {
    return [fn](ExpressionValue* result, int argc, const ExpressionValue* argv, void*) -> bool {
      if (argc < 2 || argv[0].type != ValueTypeNumber || argv[1].type != ValueTypeNumber)
        return false;
      result->type = ValueTypeNumber;
      result->number = fn(argv[0].number, argv[1].number);
      return true;
    };
  };
  Register("mem.writebyte", ValueTypeNumber, {ValueTypeNumber, ValueTypeNumber},
           memWriteNum(&NlMemWriteByte));
  Register("mem.writeword", ValueTypeNumber, {ValueTypeNumber, ValueTypeNumber},
           memWriteNum(&NlMemWriteWord));
  Register("mem.writedword", ValueTypeNumber, {ValueTypeNumber, ValueTypeNumber},
           memWriteNum(&NlMemWriteDword));
  Register("mem.writeqword", ValueTypeNumber, {ValueTypeNumber, ValueTypeNumber},
           memWriteNum(&NlMemWriteQword));
  // D94 ★B：符号名
  Register(
      "sym.name", ValueTypeString, {ValueTypeNumber},
      [](ExpressionValue* result, int argc, const ExpressionValue* argv, void*) -> bool {
        if (argc < 1 || argv[0].type != ValueTypeNumber) return false;
        const String s = NlSymName(argv[0].number);
        if (s.empty()) return false;
        char* buf = static_cast<char*>(BridgeAlloc(s.size() + 1));
        if (!buf) return false;
        std::memcpy(buf, s.c_str(), s.size() + 1);
        result->type = ValueTypeString;
        result->number = 0;
        result->string.ptr = buf;
        result->string.isOwner = true;
        return true;
      });
  // D98 ★A：名→址
  Register(
      "sym.fromname", ValueTypeNumber, {ValueTypeString},
      [](ExpressionValue* result, int argc, const ExpressionValue* argv, void*) -> bool {
        if (argc < 1 || argv[0].type != ValueTypeString || !argv[0].string.ptr) return false;
        const duint addr = NlSymFromName(argv[0].string.ptr);
        if (addr == 0) return false;
        result->type = ValueTypeNumber;
        result->number = addr;
        return true;
      });

  // D83/D86：薄 dis.*
  Register("dis.len", ValueTypeNumber, {ValueTypeNumber}, num1(&NlDisLen));
  Register("dis.iscall", ValueTypeNumber, {ValueTypeNumber}, num1(&NlDisIsCall));
  Register("dis.isbranch", ValueTypeNumber, {ValueTypeNumber}, num1(&NlDisIsBranch));
  Register("dis.isret", ValueTypeNumber, {ValueTypeNumber}, num1(&NlDisIsRet));
  Register("dis.isjmp", ValueTypeNumber, {ValueTypeNumber}, num1(&NlDisIsJmp));
  Register("dis.branchdest", ValueTypeNumber, {ValueTypeNumber}, num1(&NlDisBranchDest));
  // D88 ★B：isnop / isint3 / mnemonic
  Register("dis.isnop", ValueTypeNumber, {ValueTypeNumber}, num1(&NlDisIsNop));
  Register("dis.isint3", ValueTypeNumber, {ValueTypeNumber}, num1(&NlDisIsInt3));
  Register("dis.opcount", ValueTypeNumber, {ValueTypeNumber}, num1(&NlDisOpCount));
  auto ownStr = [](const String& s, ExpressionValue* result) -> bool {
    char* buf = static_cast<char*>(BridgeAlloc(s.size() + 1));
    if (!buf) return false;
    std::memcpy(buf, s.c_str(), s.size() + 1);
    result->type = ValueTypeString;
    result->number = 0;
    result->string.ptr = buf;
    result->string.isOwner = true;
    return true;
  };
  Register(
      "dis.mnemonic", ValueTypeString, {ValueTypeNumber},
      [ownStr](ExpressionValue* result, int argc, const ExpressionValue* argv, void*) -> bool {
        if (argc < 1 || argv[0].type != ValueTypeNumber) return false;
        const String m = NlDisMnemonic(argv[0].number);
        if (m.empty()) return false;
        return ownStr(m, result);
      });
  // D91 ★B
  Register(
      "dis.operand", ValueTypeString, {ValueTypeNumber, ValueTypeNumber},
      [ownStr](ExpressionValue* result, int argc, const ExpressionValue* argv, void*) -> bool {
        if (argc < 2 || argv[0].type != ValueTypeNumber || argv[1].type != ValueTypeNumber)
          return false;
        const String t = NlDisOperand(argv[0].number, argv[1].number);
        if (t.empty()) return false;
        return ownStr(t, result);
      });
}

bool ExpressionFunctions::isValidName(const String& name) {
  if (name.empty()) return false;
  if (!(name[0] == '_' || (name[0] >= 'a' && name[0] <= 'z') || (name[0] >= 'A' && name[0] <= 'Z')))
    return false;
  for (char c : name) {
    if (!((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '_' ||
          c == '.'))
      return false;
  }
  return true;
}

bool ExpressionFunctions::Register(const String& name, const ValueType& returnType,
                                   const std::vector<ValueType>& argTypes,
                                   const CBEXPRESSIONFUNCTION& cbFunction, void* userdata) {
  if (!cbFunction) return false;
  const auto aliases = StringUtils::Split(name, ',');
  if (aliases.empty() || !isValidName(aliases[0])) return false;

  Function f;
  f.name = aliases[0];
  f.returnType = returnType;
  f.argTypes = argTypes;
  f.cbFunction = cbFunction;
  f.userdata = userdata;
  f.aliases = aliases;

  for (const auto& alias : aliases) {
    if (!isValidName(alias)) return false;
    String key = alias;
    for (char& c : key) {
      if (c >= 'A' && c <= 'Z') c = static_cast<char>(c + 32);
    }
    if (mFunctions.count(key)) return false;
    mFunctions[key] = f;
  }
  return true;
}

bool ExpressionFunctions::RegisterAlias(const String& name, const String& alias) {
  String key = name;
  for (char& c : key) {
    if (c >= 'A' && c <= 'Z') c = static_cast<char>(c + 32);
  }
  auto it = mFunctions.find(key);
  if (it == mFunctions.end()) return false;
  it->second.aliases.push_back(alias);
  String akey = alias;
  for (char& c : akey) {
    if (c >= 'A' && c <= 'Z') c = static_cast<char>(c + 32);
  }
  mFunctions[akey] = it->second;
  return true;
}

bool ExpressionFunctions::Unregister(const String& name) {
  String key = name;
  for (char& c : key) {
    if (c >= 'A' && c <= 'Z') c = static_cast<char>(c + 32);
  }
  return mFunctions.erase(key) > 0;
}

bool ExpressionFunctions::Call(const String& name, ExpressionValue& result,
                               std::vector<ExpressionValue>& argv) {
  String key = name;
  for (char& c : key) {
    if (c >= 'A' && c <= 'Z') c = static_cast<char>(c + 32);
  }
  const auto it = mFunctions.find(key);
  if (it == mFunctions.end()) return false;
  return it->second.cbFunction(&result, static_cast<int>(argv.size()), argv.data(),
                               it->second.userdata);
}

bool ExpressionFunctions::GetType(const String& name, ValueType& returnType,
                                  std::vector<ValueType>& argTypes) {
  String key = name;
  for (char& c : key) {
    if (c >= 'A' && c <= 'Z') c = static_cast<char>(c + 32);
  }
  const auto it = mFunctions.find(key);
  if (it == mFunctions.end()) return false;
  returnType = it->second.returnType;
  argTypes = it->second.argTypes;
  return true;
}

#include "expressionfunctions.h"

#include "nl_expr_mod.h"
#include "stringutils.h"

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

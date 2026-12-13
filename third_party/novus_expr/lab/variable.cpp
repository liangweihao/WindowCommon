#include "variable.h"

#include <mutex>

namespace {
std::mutex g_varMu;
std::unordered_map<String, VAR> g_vars;

String lowerName(const char* name) {
  String s = name ? name : "";
  for (char& c : s) {
    if (c >= 'A' && c <= 'Z') c = static_cast<char>(c + 32);
  }
  return s;
}
}  // namespace

void varsetvalue(VAR* Var, VAR_VALUE* Value) {
  if (!Var || !Value) return;
  Var->value = *Value;
}

bool varset(const char* Name, VAR_VALUE* Value, bool /*ReadOnly*/) {
  if (!Name || !*Name || !Value) return false;
  std::lock_guard<std::mutex> lock(g_varMu);
  auto& v = g_vars[lowerName(Name)];
  v.name = Name;
  v.value = *Value;
  return true;
}

void varinit() {
  std::lock_guard<std::mutex> lock(g_varMu);
  g_vars.clear();
  VAR_VALUE tru{};
  tru.u.value = 1;
  tru.type = VAR_UINT;
  tru.size = sizeof(duint);
  g_vars["true"] = VAR{"true", "", VAR_READONLY, tru};
  VAR_VALUE fal{};
  fal.u.value = 0;
  fal.type = VAR_UINT;
  fal.size = sizeof(duint);
  g_vars["false"] = VAR{"false", "", VAR_READONLY, fal};
}

void varfree() {
  std::lock_guard<std::mutex> lock(g_varMu);
  g_vars.clear();
}

bool varnew(const char* Name, duint Value, VAR_TYPE Type) {
  if (!Name || !*Name) return false;
  std::lock_guard<std::mutex> lock(g_varMu);
  const String key = lowerName(Name);
  if (g_vars.count(key)) return false;
  VAR v;
  v.name = Name;
  v.type = Type;
  v.value.type = VAR_UINT;
  v.value.u.value = Value;
  v.value.size = sizeof(duint);
  g_vars[key] = v;
  return true;
}

bool varget(const char* Name, VAR_VALUE* Value, int* Size, VAR_TYPE* Type) {
  if (!Name || !Value) return false;
  std::lock_guard<std::mutex> lock(g_varMu);
  const auto it = g_vars.find(lowerName(Name));
  if (it == g_vars.end()) return false;
  *Value = it->second.value;
  if (Size) *Size = it->second.value.size;
  if (Type) *Type = it->second.type;
  return true;
}

bool varget(const char* Name, duint* Value, int* Size, VAR_TYPE* Type) {
  VAR_VALUE vv;
  if (!varget(Name, &vv, Size, Type)) return false;
  if (vv.type != VAR_UINT) return false;
  if (Value) *Value = vv.u.value;
  return true;
}

bool varget(const char* Name, char* String, int* Size, VAR_TYPE* Type) {
  VAR_VALUE vv;
  if (!varget(Name, &vv, Size, Type)) return false;
  if (vv.type != VAR_STRING || !vv.u.data) return false;
  if (!String || !Size || *Size <= 0) return false;
  // Lab: string vars not used for breakCondition first knife
  return false;
}

bool varset(const char* Name, duint Value, bool ReadOnly) {
  VAR_VALUE vv;
  vv.type = VAR_UINT;
  vv.u.value = Value;
  vv.size = sizeof(duint);
  if (!varset(Name, &vv, ReadOnly)) return false;
  if (ReadOnly) {
    std::lock_guard<std::mutex> lock(g_varMu);
    auto it = g_vars.find(lowerName(Name));
    if (it != g_vars.end()) it->second.type = VAR_READONLY;
  }
  return true;
}

bool varset(const char* Name, const char* /*Value*/, bool /*ReadOnly*/) {
  (void)Name;
  return false;
}

int vardel(const char* Name, bool DelSystem) {
  if (!Name) return 0;
  std::lock_guard<std::mutex> lock(g_varMu);
  const auto it = g_vars.find(lowerName(Name));
  if (it == g_vars.end()) return 0;
  if (!DelSystem && it->second.type == VAR_SYSTEM) return 0;
  g_vars.erase(it);
  return 1;
}

bool vargettype(const char* Name, VAR_TYPE* Type, VAR_VALUE_TYPE* ValueType) {
  if (!Name) return false;
  std::lock_guard<std::mutex> lock(g_varMu);
  const auto it = g_vars.find(lowerName(Name));
  if (it == g_vars.end()) return false;
  if (Type) *Type = it->second.type;
  if (ValueType) *ValueType = it->second.value.type;
  return true;
}

std::vector<VAR> varenum() {
  std::lock_guard<std::mutex> lock(g_varMu);
  std::vector<VAR> out;
  out.reserve(g_vars.size());
  for (const auto& kv : g_vars) out.push_back(kv.second);
  return out;
}

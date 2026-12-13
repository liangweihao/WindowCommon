# NovusLab · novus_expr (D57 ★C)
# Vendor: NovusDbg ExpressionParser + stringutils
# Lab: Titan-backed value atoms + breakCondition API

cmake_minimum_required(VERSION 3.21)

if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
  project(novus_expr LANGUAGES CXX)
endif()

add_library(novus_expr STATIC
  vendor/expressionparser.cpp
  vendor/stringutils.cpp
  lab/console.cpp
  lab/variable.cpp
  lab/expressionfunctions.cpp
  lab/value.cpp
  lab/nl_expr_mod.cpp
  lab/nl_expr_dis.cpp
  lab/nl_break_condition.cpp
)

target_include_directories(novus_expr
  PUBLIC
    "${CMAKE_CURRENT_SOURCE_DIR}/include"
  PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/lab"
    "${CMAKE_CURRENT_SOURCE_DIR}/vendor"
)

# Titan + Zydis for GetContextDataEx / MemoryReadSafe / dis.*
if(NOT TARGET TitanEngine)
  message(FATAL_ERROR "novus_expr requires TitanEngine (add novus_engine before novus_expr)")
endif()
if(NOT TARGET zydis_wrapper)
  message(FATAL_ERROR "novus_expr requires zydis_wrapper (for D83 dis.*)")
endif()

target_link_libraries(novus_expr PUBLIC TitanEngine Psapi zydis_wrapper)
if(WIN32)
  target_link_libraries(novus_expr PUBLIC Dbghelp)
endif()
target_include_directories(novus_expr PRIVATE
  "${CMAKE_CURRENT_SOURCE_DIR}/../novus_engine/include"
  "${CMAKE_CURRENT_SOURCE_DIR}/../novus_engine/zydis_wrapper"
)

if(MSVC)
  target_compile_options(novus_expr PRIVATE /W3 /utf-8 /EHsc)
  target_compile_definitions(novus_expr PRIVATE _CRT_SECURE_NO_WARNINGS UNICODE _UNICODE)
endif()

# Optional smoke: eval "1+1" without a debuggee (numbers only)
option(NOVUS_EXPR_BUILD_SMOKE "Build nl_expr_smoke" ON)
if(NOVUS_EXPR_BUILD_SMOKE)
  add_executable(nl_expr_smoke smoke/nl_expr_smoke.cpp)
  target_link_libraries(nl_expr_smoke PRIVATE novus_expr)
  if(MSVC)
    target_compile_options(nl_expr_smoke PRIVATE /W3 /utf-8 /EHsc)
    target_compile_definitions(nl_expr_smoke PRIVATE _CRT_SECURE_NO_WARNINGS UNICODE _UNICODE)
  endif()
endif()

# NovusLab C++ exact-dword scan core (D48 / D46 E1). Not ForgeLab .pas.
# Smoke only — do not wire ScanMode UI here.

cmake_minimum_required(VERSION 3.21)

if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
  project(novus_scan LANGUAGES CXX)
endif()

add_library(novus_scan STATIC
  src/ExactDwordScanner.cpp
  src/MemoryDword.cpp
  src/PointerScan.cpp
  src/AobScan.cpp
  src/StringScan.cpp
  src/ThinAa.cpp
  src/ProcessTargets.cpp
)
target_include_directories(novus_scan PUBLIC
  "${CMAKE_CURRENT_SOURCE_DIR}/include"
)
target_compile_features(novus_scan PUBLIC cxx_std_17)
if(MSVC)
  target_compile_options(novus_scan PRIVATE /W3 /utf-8 /EHsc)
  target_compile_definitions(novus_scan PRIVATE _CRT_SECURE_NO_WARNINGS UNICODE _UNICODE)
endif()
if(WIN32)
  target_link_libraries(novus_scan PUBLIC Psapi)
else()
  target_link_libraries(novus_scan PUBLIC)
endif()

option(NOVUS_SCAN_BUILD_SMOKE "Build nl_scan_smoke" ON)
if(NOVUS_SCAN_BUILD_SMOKE)
  add_executable(nl_scan_smoke smoke/nl_scan_smoke.cpp)
  target_link_libraries(nl_scan_smoke PRIVATE novus_scan)
  if(MSVC)
    target_compile_options(nl_scan_smoke PRIVATE /W3 /utf-8 /EHsc)
    target_compile_definitions(nl_scan_smoke PRIVATE _CRT_SECURE_NO_WARNINGS UNICODE _UNICODE)
  endif()
endif()

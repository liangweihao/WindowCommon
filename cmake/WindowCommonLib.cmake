# WindowCommonLib.cmake — no project()
# Callers MUST set WC_ROOT before include (R-WC1). Used from repo root and NovusLab.

if(NOT DEFINED WC_ROOT OR WC_ROOT STREQUAL "")
  message(FATAL_ERROR "WindowCommonLib.cmake: set WC_ROOT before include (R-WC1)")
endif()

# Single source list for static + SHARED (R-WC4)
set(WC_LIB_SOURCES
  "${WC_ROOT}/src/wc_pe_backend.cpp"
  "${WC_ROOT}/src/wc_path_session.cpp"
  "${WC_ROOT}/src/wc_path_ui.cpp"
  "${WC_ROOT}/src/wc_api_session.cpp"
)
set(WC_PUBLIC_INCLUDE "${WC_ROOT}/include")

if(NOT TARGET pe-parse)
  set(BUILD_SHARED_LIBS OFF CACHE BOOL "" FORCE)
  set(BUILD_COMMAND_LINE_TOOLS OFF CACHE BOOL "" FORCE)
  set(PEPARSE_LIBRARY_WARNINGS OFF CACHE BOOL "" FORCE)
  add_subdirectory(
    "${WC_ROOT}/third_party/pe-parse/pe-parser-library"
    "${CMAKE_BINARY_DIR}/wc_peparse"
    EXCLUDE_FROM_ALL)
endif()

if(NOT TARGET WindowCommon_static)
  add_library(WindowCommon_static STATIC ${WC_LIB_SOURCES})
  target_include_directories(WindowCommon_static PUBLIC "${WC_PUBLIC_INCLUDE}")
  target_compile_definitions(WindowCommon_static PUBLIC WC_STATIC)
  target_link_libraries(WindowCommon_static PUBLIC pe-parse)
  if(WIN32)
    target_link_libraries(WindowCommon_static PUBLIC user32 shell32)
  endif()
  if(MSVC)
    target_compile_options(WindowCommon_static PRIVATE /W3 /utf-8 /EHsc)
    target_compile_definitions(WindowCommon_static PRIVATE _CRT_SECURE_NO_WARNINGS)
  endif()
endif()

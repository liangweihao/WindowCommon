cmake_minimum_required(VERSION 3.16)
project(WindowCommon VERSION 0.2.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

option(WC_BUILD_TOOLS "Build wc_peinfo CLI" ON)
option(WC_BUILD_SHARED "Build shared WindowCommon.dll" ON)

# Vendored trailofbits/pe-parse (library only)
set(BUILD_SHARED_LIBS OFF CACHE BOOL "" FORCE)
set(BUILD_COMMAND_LINE_TOOLS OFF CACHE BOOL "" FORCE)
set(PEPARSE_LIBRARY_WARNINGS OFF CACHE BOOL "" FORCE)
add_subdirectory(third_party/pe-parse/pe-parser-library EXCLUDE_FROM_ALL)

set(WC_SOURCES
  src/wc_pe_backend.cpp
  src/wc_path_session.cpp
  src/wc_path_ui.cpp
  src/wc_api_session.cpp
)
set(WC_PUBLIC_INCLUDE ${CMAKE_CURRENT_SOURCE_DIR}/include)

add_library(WindowCommon_static STATIC ${WC_SOURCES})
target_include_directories(WindowCommon_static PUBLIC ${WC_PUBLIC_INCLUDE})
target_compile_definitions(WindowCommon_static PUBLIC WC_STATIC)
target_link_libraries(WindowCommon_static PUBLIC pe-parse)
if (WIN32)
  target_link_libraries(WindowCommon_static PUBLIC user32 shell32)
endif()
if (MSVC)
  target_compile_options(WindowCommon_static PRIVATE /W3 /utf-8 /EHsc)
  target_compile_definitions(WindowCommon_static PRIVATE _CRT_SECURE_NO_WARNINGS)
endif()

if (WC_BUILD_SHARED)
  add_library(WindowCommon SHARED ${WC_SOURCES})
  target_include_directories(WindowCommon PUBLIC ${WC_PUBLIC_INCLUDE})
  target_compile_definitions(WindowCommon PRIVATE WC_BUILD_DLL)
  target_link_libraries(WindowCommon PUBLIC pe-parse)
  if (WIN32)
    target_link_libraries(WindowCommon PUBLIC user32 shell32)
  endif()
  set_target_properties(WindowCommon PROPERTIES OUTPUT_NAME WindowCommon)
  if (MSVC)
    target_compile_options(WindowCommon PRIVATE /W3 /utf-8 /EHsc)
    target_compile_definitions(WindowCommon PRIVATE _CRT_SECURE_NO_WARNINGS)
  endif()
endif()

if (WC_BUILD_TOOLS)
  add_executable(wc_peinfo tools/wc_peinfo.c)
  target_link_libraries(wc_peinfo PRIVATE WindowCommon_static)
endif()

install(DIRECTORY include/WindowCommon DESTINATION include)
install(TARGETS WindowCommon_static ARCHIVE DESTINATION lib)
if (WC_BUILD_SHARED)
  install(TARGETS WindowCommon RUNTIME DESTINATION bin ARCHIVE DESTINATION lib LIBRARY DESTINATION lib)
endif()
if (WC_BUILD_TOOLS)
  install(TARGETS wc_peinfo RUNTIME DESTINATION bin)
endif()

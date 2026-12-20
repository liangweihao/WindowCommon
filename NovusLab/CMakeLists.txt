cmake_minimum_required(VERSION 3.21)
# C required: WindowCommonLib → pe-parse (and wc sources build as CXX; pe-parse has C++/C).
project(NovusLab VERSION 0.1.0 LANGUAGES CXX C)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

find_package(Qt6 COMPONENTS Widgets QUIET)
if (NOT Qt6_FOUND)
  find_package(Qt5 5.15 COMPONENTS Widgets REQUIRED)
  set(NL_QT_PACKAGE Qt5)
else()
  set(NL_QT_PACKAGE Qt6)
endif()

set(NL_SOURCES
  src/main.cpp
  src/MainWindow.cpp
  src/MainWindow.h
  src/SessionState.cpp
  src/SessionState.h
  src/platform/ProcessAnchor.cpp
  src/platform/ProcessAnchor.h
  src/widgets/BottomStatusPanel.cpp
  src/widgets/BottomStatusPanel.h
  src/widgets/IdeSideRail.cpp
  src/widgets/IdeSideRail.h
  src/widgets/ProcessPickerDialog.cpp
  src/widgets/ProcessPickerDialog.h
  src/pages/AttachEmptyPage.cpp
  src/pages/AttachEmptyPage.h
  src/pages/DebugModePage.cpp
  src/pages/DebugModePage.h
  src/pages/ScanModePage.cpp
  src/pages/ScanModePage.h
  src/pages/InspectModePage.cpp
  src/pages/InspectModePage.h
  src/pages/SettingsModePage.cpp
  src/pages/SettingsModePage.h
  src/widgets/ToolDialog.h
  src/inspect/InspectHostBridge.cpp
  src/inspect/InspectHostBridge.h
  src/backend/DebugBackendClient.cpp
  src/backend/DebugBackendClient.h
  src/backend/DebugBackendNet.cpp
  src/backend/ScanWorkerClient.cpp
  src/backend/ScanWorkerClient.h
  src/backend/AddressTableClient.cpp
  src/backend/AddressTableClient.h
  src/theme/CoderNightTheme.cpp
  src/theme/CoderNightTheme.h
  src/theme/PseudoCodeHighlighter.cpp
  src/theme/PseudoCodeHighlighter.h
  src/theme/DumpHighlighter.cpp
  src/theme/DumpHighlighter.h
  src/mcp/McpBridge.cpp
  src/mcp/McpBridge.h
  resources/novuslab.qrc
)

add_executable(NovusLab WIN32 ${NL_SOURCES})
target_include_directories(NovusLab PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)
target_link_libraries(NovusLab PRIVATE ${NL_QT_PACKAGE}::Widgets)

# Windows Explorer / taskbar EXE icon (multi-size .ico)
if (WIN32)
  target_sources(NovusLab PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/resources/novuslab.rc")
endif()

if (MSVC)
  # MainWindow ★B connects 堆肥后触发 C1128；/bigobj 放宽 COFF 节数上限
  target_compile_options(NovusLab PRIVATE /W3 /utf-8 /EHsc /bigobj)
  target_compile_definitions(NovusLab PRIVATE _CRT_SECURE_NO_WARNINGS UNICODE _UNICODE)
  # DebugModePage 构造函数极大（单函数上万行局部对象），默认 1MB 栈易 STATUS_STACK_OVERFLOW。
  target_link_options(NovusLab PRIVATE "/STACK:16777216")
endif()

# I1.1 / C2+K1+R-WC: whole WindowCommon_static (pe+path+api); no SHARED in Lab.
set(WC_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/..")
set(WC_BUILD_SHARED OFF CACHE BOOL "Build shared WindowCommon.dll" FORCE)
include("${WC_ROOT}/cmake/WindowCommonLib.cmake")
target_link_libraries(NovusLab PRIVATE WindowCommon_static)
if (WIN32)
  target_link_libraries(NovusLab PRIVATE Psapi Iphlpapi Advapi32 Ws2_32)
endif()

# D44/D50: vendor Titan/Zydis; 64A links into NovusLab shell.
option(NOVUSLAB_BUILD_VENDOR_ENGINE "Build third_party/novus_engine (D44)" ON)
if (NOVUSLAB_BUILD_VENDOR_ENGINE)
  add_subdirectory(
    "${CMAKE_CURRENT_SOURCE_DIR}/../third_party/novus_engine"
    "${CMAKE_BINARY_DIR}/novus_engine"
  )
  target_link_libraries(NovusLab PRIVATE TitanEngine zydis_wrapper dbghelp)
  target_include_directories(NovusLab PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/../third_party/novus_engine/include"
    "${CMAKE_CURRENT_SOURCE_DIR}/../third_party/novus_engine/zydis_wrapper"
  )
  # Deploy NvEngine.dll next to NovusLab.exe
  add_custom_command(TARGET NovusLab POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
      "$<TARGET_FILE:TitanEngine>"
      "$<TARGET_FILE_DIR:NovusLab>"
    COMMENT "Copy NvEngine.dll beside NovusLab"
  )

  # D57 ★C：【NovusDbg】ExpressionParser + Lab Titan 原子 → breakCondition
  add_subdirectory(
    "${CMAKE_CURRENT_SOURCE_DIR}/../third_party/novus_expr"
    "${CMAKE_BINARY_DIR}/novus_expr"
  )
  target_link_libraries(NovusLab PRIVATE novus_expr)
endif()

# D48/D49: C++ exact-dword scan core; 61A links into NovusLab shell.
option(NOVUSLAB_BUILD_NOVUS_SCAN "Build third_party/novus_scan (D48)" ON)
if (NOVUSLAB_BUILD_NOVUS_SCAN)
  add_subdirectory(
    "${CMAKE_CURRENT_SOURCE_DIR}/../third_party/novus_scan"
    "${CMAKE_BINARY_DIR}/novus_scan"
  )
  target_link_libraries(NovusLab PRIVATE novus_scan)
endif()

# Ghidra native decompiler (Apache-2.0) — live-memory dual path for pseudocode.
option(NOVUSLAB_BUILD_GHIDRA_DECOMP "Build Ghidra decompiler + sleigh specs" ON)
set(_NL_GHIDRA_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/../third_party/ghidra_decompiler")
if (NOVUSLAB_BUILD_GHIDRA_DECOMP AND EXISTS "${_NL_GHIDRA_ROOT}/ghidra/decompile/cpp/libdecomp.cc")
  add_subdirectory("${_NL_GHIDRA_ROOT}" "${CMAKE_BINARY_DIR}/ghidra_decompiler")
  target_sources(NovusLab PRIVATE
    src/decompile/GhidraDecompileService.cpp
    src/decompile/GhidraDecompileService.h
  )
  target_link_libraries(NovusLab PRIVATE ghidra_decomp ghidra_zlib)
  target_compile_definitions(NovusLab PRIVATE NOVUSLAB_HAS_GHIDRA_DECOMP=1)
  add_dependencies(NovusLab ghidra_sleigh_specs)
  add_custom_command(TARGET NovusLab POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
      "${GHIDRA_DECOMPILER_SPEC_DIR}"
      "$<TARGET_FILE_DIR:NovusLab>/decompiler"
    COMMENT "Copy Ghidra sleigh specs beside NovusLab"
  )
elseif (NOVUSLAB_BUILD_GHIDRA_DECOMP)
  message(WARNING "NOVUSLAB_BUILD_GHIDRA_DECOMP=ON but sources missing; run third_party/ghidra_decompiler/fetch-ghidra.ps1")
endif()

install(TARGETS NovusLab RUNTIME DESTINATION bin)

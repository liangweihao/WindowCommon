cmake_minimum_required(VERSION 3.21)
project(NovusLab VERSION 0.1.0 LANGUAGES CXX)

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
  src/widgets/BottomStatusPanel.cpp
  src/widgets/BottomStatusPanel.h
  src/pages/AttachEmptyPage.cpp
  src/pages/AttachEmptyPage.h
  src/pages/DebugModePage.cpp
  src/pages/DebugModePage.h
  src/pages/ScanModePage.cpp
  src/pages/ScanModePage.h
  src/pages/InspectModePage.cpp
  src/pages/InspectModePage.h
  src/backend/DebugBackendClient.cpp
  src/backend/DebugBackendClient.h
  src/backend/ScanWorkerClient.cpp
  src/backend/ScanWorkerClient.h
)

add_executable(NovusLab WIN32 ${NL_SOURCES})
target_include_directories(NovusLab PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)
target_link_libraries(NovusLab PRIVATE ${NL_QT_PACKAGE}::Widgets)

if (MSVC)
  target_compile_options(NovusLab PRIVATE /W3 /utf-8 /EHsc)
  target_compile_definitions(NovusLab PRIVATE _CRT_SECURE_NO_WARNINGS UNICODE _UNICODE)
endif()

install(TARGETS NovusLab RUNTIME DESTINATION bin)

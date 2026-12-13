# NovusLab vendor engines (D42 / D44) — copy of NovusDbg Titan + zydis_wrapper.
# Do not wire NovusLab UI here; smoke only proves the tree builds.

cmake_minimum_required(VERSION 3.21)

if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
  project(novus_engine LANGUAGES C CXX)
endif()

# D61：DLL Init 需 LOADERX64/X86 嵌入资源（InitDLLDebugW → EngineExtractResource）。
# LibraryLoader.exe 放在 TitanEngineLoaders/LibraryLoader/{x64,x32}/。
set(TITANENGINE_RESOURCES ON CACHE BOOL "TitanEngine resources" FORCE)

add_subdirectory(TitanEngine)
add_subdirectory(zydis_wrapper)

# Expose include roots for consumers / smoke.
if(TARGET TitanEngine)
  target_include_directories(TitanEngine PUBLIC
    "${CMAKE_CURRENT_SOURCE_DIR}/TitanEngine/TitanEngine"
  )
endif()

option(NOVUS_ENGINE_BUILD_SMOKE "Build nl_engine_smoke (link-only)" ON)
if(NOVUS_ENGINE_BUILD_SMOKE)
  add_executable(nl_engine_smoke smoke/nl_engine_smoke.cpp)
  target_link_libraries(nl_engine_smoke PRIVATE TitanEngine zydis_wrapper)
  target_include_directories(nl_engine_smoke PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/include"
    "${CMAKE_CURRENT_SOURCE_DIR}/zydis_wrapper"
  )
  if(MSVC)
    target_compile_options(nl_engine_smoke PRIVATE /W3 /utf-8 /EHsc)
    target_compile_definitions(nl_engine_smoke PRIVATE _CRT_SECURE_NO_WARNINGS UNICODE _UNICODE)
  endif()
endif()

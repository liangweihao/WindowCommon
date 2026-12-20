# Ghidra native decompiler (Apache-2.0) — Fathom-shaped subset under ghidra/
# Builds lib + sleigh compiler; compiles x86 / x86-64 .sla at configure/build time.

cmake_minimum_required(VERSION 3.21)

if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
  project(ghidra_decompiler LANGUAGES C CXX)
endif()

set(GHIDRA "${CMAKE_CURRENT_SOURCE_DIR}/ghidra")
set(CPP "${GHIDRA}/decompile/cpp")

if(NOT EXISTS "${CPP}/libdecomp.cc")
  message(FATAL_ERROR
    "ghidra decompiler sources missing at ${CPP}. Run fetch-ghidra.ps1")
endif()

set(CORE xml marshal space float address pcoderaw translate opcodes metatype globalcontext)
set(DECCORE capability architecture options graph cover block cast typeop database cpool
  comment stringmanage modelrules fspec action loadimage grammar varnode op type
  variable varmap jumptable emulate emulateutil flow userop expression multiprecision
  funcdata funcdata_block funcdata_op funcdata_varnode unionresolve pcodeinject
  heritage prefersplit rangeutil ruleaction subflow blockaction merge double
  transform constseq bitfield coreaction condexe override dynamic crc32 prettyprint
  printlanguage printc printjava memstate opbehavior paramid signature)
set(SLEIGH sleigh pcodeparse pcodecompile sleighbase slghsymbol
  slghpatexpress slghpattern semantics context slaformat compression filemanage)
set(SLACOMP slgh_compile slghparse slghscan)
set(LIBEXTRA sleigh_arch inject_sleigh libdecomp)
file(GLOB ZLIB_SOURCES "${GHIDRA}/decompile/zlib/*.c")

function(ghidra_sources out)
  set(result)
  foreach(name ${ARGN})
    list(APPEND result "${CPP}/${name}.cc")
  endforeach()
  set(${out} ${result} PARENT_SCOPE)
endfunction()

ghidra_sources(LIB_SOURCES ${CORE} ${DECCORE} ${SLEIGH} ${LIBEXTRA})
ghidra_sources(SLA_SOURCES ${CORE} ${SLEIGH} ${SLACOMP})

set(GHIDRA_DEFINITIONS LOCAL_ZLIB NO_GZIP WINDOWS _WINDOWS _SECURE_SCL=0 _HAS_ITERATOR_DEBUGGING=0
  _CRT_SECURE_NO_DEPRECATE _CRT_NONSTDC_NO_DEPRECATE _CRT_SECURE_NO_WARNINGS)
if(CMAKE_SIZEOF_VOID_P EQUAL 8)
  list(APPEND GHIDRA_DEFINITIONS WIN64 _WIN64)
endif()
set(GHIDRA_OPTIONS /EHsc /bigobj /W0 /utf-8)

add_library(ghidra_zlib STATIC ${ZLIB_SOURCES})
target_compile_definitions(ghidra_zlib PRIVATE ${GHIDRA_DEFINITIONS})
target_compile_options(ghidra_zlib PRIVATE /W0)

# OBJECT so print-language / arch static registrars stay linked
add_library(ghidra_decomp OBJECT ${LIB_SOURCES})
target_compile_features(ghidra_decomp PUBLIC cxx_std_17)
target_include_directories(ghidra_decomp PUBLIC "${CPP}")
target_compile_definitions(ghidra_decomp PUBLIC ${GHIDRA_DEFINITIONS})
target_compile_options(ghidra_decomp PRIVATE ${GHIDRA_OPTIONS})
target_link_libraries(ghidra_decomp PUBLIC ghidra_zlib)

add_executable(ghidra_sleigh ${SLA_SOURCES})
target_compile_features(ghidra_sleigh PRIVATE cxx_std_17)
target_include_directories(ghidra_sleigh PRIVATE "${CPP}")
target_compile_definitions(ghidra_sleigh PRIVATE ${GHIDRA_DEFINITIONS})
target_compile_options(ghidra_sleigh PRIVATE ${GHIDRA_OPTIONS})
target_link_libraries(ghidra_sleigh PRIVATE ghidra_zlib)

set(LANGUAGES "${GHIDRA}/x86/languages")
set(SPEC_OUT "${CMAKE_CURRENT_BINARY_DIR}/decompiler")
file(MAKE_DIRECTORY "${SPEC_OUT}")
file(GLOB LANGUAGE_FILES "${LANGUAGES}/*.ldefs" "${LANGUAGES}/*.pspec" "${LANGUAGES}/*.cspec")
set(SPEC_FILES)
foreach(file ${LANGUAGE_FILES})
  get_filename_component(name "${file}" NAME)
  add_custom_command(OUTPUT "${SPEC_OUT}/${name}"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different "${file}" "${SPEC_OUT}/${name}"
    DEPENDS "${file}")
  list(APPEND SPEC_FILES "${SPEC_OUT}/${name}")
endforeach()
file(GLOB SLEIGH_INCLUDES "${LANGUAGES}/*.sinc")
foreach(spec x86 x86-64)
  add_custom_command(OUTPUT "${SPEC_OUT}/${spec}.sla"
    COMMAND ${CMAKE_COMMAND} -E make_directory "${SPEC_OUT}"
    COMMAND $<TARGET_FILE:ghidra_sleigh> "${LANGUAGES}/${spec}.slaspec" "${SPEC_OUT}/${spec}.sla"
    DEPENDS ghidra_sleigh "${LANGUAGES}/${spec}.slaspec" ${SLEIGH_INCLUDES}
    COMMENT "sleigh ${spec}.slaspec")
  list(APPEND SPEC_FILES "${SPEC_OUT}/${spec}.sla")
endforeach()
add_custom_target(ghidra_sleigh_specs ALL DEPENDS ${SPEC_FILES})

# Expose spec output dir for consumers (copy beside NovusLab.exe)
set(GHIDRA_DECOMPILER_SPEC_DIR "${SPEC_OUT}" CACHE INTERNAL "Compiled sleigh specs dir")

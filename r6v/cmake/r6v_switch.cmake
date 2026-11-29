# r6v_switch.cmake - the recompiled tree and the SDK for the Rainbow Six: Vegas Switch build.
#
#   R6V_GEN_DIR   generated/default of tools/codegen.sh (made from YOUR default.xex; never committed)
#   REXSDK_DIR    this repository's sdk/ (rexglue-sdk-nx, with sdk-patches/ applied)
#
# The tree is compiled as a mirror of symlinks (tools/prepare_tree.py) whose PCH is the Switch one
# (tools/make_nx_pch.py: GCC's DEFINE_REX_FUNC, per-thread mtmsrd regions).

set(R6V_GEN_DIR "" CACHE PATH "generated/default of tools/codegen.sh (holds sources.cmake)")
if(NOT EXISTS "${R6V_GEN_DIR}/sources.cmake")
    message(FATAL_ERROR
        "R6V_GEN_DIR must point at the codegen output of your default.xex "
        "(no sources.cmake under '${R6V_GEN_DIR}'). Run r6v/tools/codegen.sh first.")
endif()

set(REXSDK_DIR "" CACHE PATH "Path to the rexglue-sdk-nx source tree")
if(NOT REXSDK_DIR)
    get_filename_component(REXSDK_DIR "${CMAKE_CURRENT_LIST_DIR}/../../sdk" ABSOLUTE)
endif()
add_subdirectory("${REXSDK_DIR}" rexglue-sdk)
message(STATUS "r6v: ReXGlue SDK from ${REXSDK_DIR}")

find_package(Python3 3.10 REQUIRED COMPONENTS Interpreter)
set(R6V_TREE "${CMAKE_BINARY_DIR}/generated_nx")
execute_process(
    COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_LIST_DIR}/../tools/prepare_tree.py"
            "${R6V_GEN_DIR}" "${R6V_TREE}"
    RESULT_VARIABLE _r6v_tree_rc)
if(NOT _r6v_tree_rc EQUAL 0)
    message(FATAL_ERROR "r6v: tools/prepare_tree.py failed (${_r6v_tree_rc})")
endif()
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS
    "${R6V_GEN_DIR}/r6v_pch.h"
    "${R6V_GEN_DIR}/sources.cmake"
    "${CMAKE_CURRENT_LIST_DIR}/../tools/prepare_tree.py"
    "${CMAKE_CURRENT_LIST_DIR}/../tools/make_nx_pch.py")

set(REXGLUE_RECOMP_DEBUG_INFO "none" CACHE STRING
    "Debug info level for generated code: line-tables-only, full, or none")
set(REXGLUE_RECOMP_OPTIONS "")
if(REXGLUE_RECOMP_DEBUG_INFO STREQUAL "none")
    list(APPEND REXGLUE_RECOMP_OPTIONS $<$<CXX_COMPILER_ID:Clang,AppleClang,GNU>:-g0>)
endif()

include("${R6V_TREE}/sources.cmake")
set(R6V_GUEST_SOURCES ${GENERATED_SOURCES})
set_source_files_properties(${R6V_GUEST_SOURCES} PROPERTIES COMPILE_OPTIONS "${REXGLUE_RECOMP_OPTIONS}")
# r6v_register.cpp is one function of tens of thousands of SetFunction calls, run once at boot:
# GCC at -O3 spends a very long time on it. Unoptimized it builds quickly and costs nothing at run time.
set_property(SOURCE "${R6V_TREE}/r6v_register.cpp" APPEND PROPERTY COMPILE_OPTIONS -O0)
list(LENGTH R6V_GUEST_SOURCES _r6v_n)
message(STATUS "r6v: ${_r6v_n} recompiled sources from ${R6V_GEN_DIR}")

# Usage: r6v_setup_target(<target> [GPU_PLUGINS xenos])
macro(r6v_setup_target target_name)
    add_library(${target_name}_recomp OBJECT ${R6V_GUEST_SOURCES})
    target_include_directories(${target_name}_recomp PRIVATE "${R6V_TREE}" "${CMAKE_CURRENT_SOURCE_DIR}/src")
    target_link_libraries(${target_name}_recomp PRIVATE rex::runtime)
    rexglue_apply_target_settings(${target_name}_recomp)
    target_precompile_headers(${target_name}_recomp PRIVATE "${R6V_TREE}/r6v_pch.h")
    target_compile_options(${target_name}_recomp PRIVATE ${REXGLUE_RECOMP_OPTIONS})
    target_link_libraries(${target_name} PRIVATE ${target_name}_recomp)
    target_include_directories(${target_name} PRIVATE "${R6V_TREE}" "${CMAKE_CURRENT_SOURCE_DIR}/src")
    target_link_libraries(${target_name} PRIVATE rex::runtime)
    rexglue_configure_target(${target_name} ${ARGN})
endmacro()

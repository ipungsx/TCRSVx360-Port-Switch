# r6v - Tom Clancy's Rainbow Six: Vegas (Xbox 360) on the Nintendo Switch, as a homebrew NRO.
#
# Modelled on condemned-nx / ds2-nx. No recompiled game code is stored in this repository:
# r6v/tools/codegen.sh generates it from YOUR default.xex with ReXGlue v0.10.0 (recomp/).
#
# Configure (Switch; r6v/tools/build_linux.sh does all of this):
#   cmake -S r6v -B r6v/out/sw -G Ninja -DCMAKE_BUILD_TYPE=Release \
#     -DCMAKE_TOOLCHAIN_FILE=tools/switch/cmake/switch-devkitA64.cmake \
#     -DREXSDK_DIR=$PWD/sdk -DR6V_GEN_DIR=$PWD/r6v/recomp/generated/default -DREXGLUE_SWITCH_DEKO3D=ON
#   cmake --build r6v/out/sw

cmake_minimum_required(VERSION 3.25)
project(r6v LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include(cmake/r6v_switch.cmake)

set(R6V_SOURCES
    src/main.cpp
    src/r6v_cpu.cpp
    src/r6v_shader_dump.cpp
    src/r6v_shaders.cpp
    src/r6v_menu.cpp
    src/r6v_stubs.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/../shaders/ds_shader_library.cpp
)
if(REXGLUE_SWITCH_DEKO3D)
    list(APPEND R6V_SOURCES src/r6v_gpu.cpp)
endif()

add_executable(r6v ${R6V_SOURCES})

if(REXGLUE_SWITCH_DEKO3D)
    r6v_setup_target(r6v)
    rexglue_switch_add_deko3d(r6v)
    target_compile_definitions(r6v PRIVATE R6V_DEKO3D=1)
else()
    r6v_setup_target(r6v GPU_PLUGINS xenos)
endif()

target_include_directories(r6v PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/../shaders
    ${REXSDK_DIR}/thirdparty/xxHash)

set(R6V_VERSION "0.1.7")
if(CMAKE_SYSTEM_NAME STREQUAL "NintendoSwitch" OR NINTENDO_SWITCH OR DEFINED DEVKITPRO)
    target_compile_options(r6v PRIVATE -fno-math-errno -fno-trapping-math)
endif()
execute_process(COMMAND git rev-parse --short=10 HEAD WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
                OUTPUT_VARIABLE R6V_COMMIT OUTPUT_STRIP_TRAILING_WHITESPACE ERROR_QUIET)
if(NOT R6V_COMMIT)
    set(R6V_COMMIT "unknown")
endif()
target_compile_definitions(r6v PRIVATE R6V_VERSION="${R6V_VERSION}" R6V_COMMIT="${R6V_COMMIT}")

# XDK shader-creation hook symbols (verified on retail default.xex, Title ID 555307D6, v0.0.0.1).
set(R6V_HOOK_CREATE_VERTEX_SHADER "sub_823997E8" CACHE STRING "Guest symbol name for D3DDevice_CreateVertexShader")
set(R6V_HOOK_CREATE_PIXEL_SHADER "sub_823996F0" CACHE STRING "Guest symbol name for D3DDevice_CreatePixelShader")
if(R6V_HOOK_CREATE_VERTEX_SHADER)
    target_compile_definitions(r6v PRIVATE R6V_HOOK_CREATE_VERTEX_SHADER=${R6V_HOOK_CREATE_VERTEX_SHADER})
endif()
if(R6V_HOOK_CREATE_PIXEL_SHADER)
    target_compile_definitions(r6v PRIVATE R6V_HOOK_CREATE_PIXEL_SHADER=${R6V_HOOK_CREATE_PIXEL_SHADER})
endif()

# Debug modes (ZL + ZR shortcuts, telemetria.flag) are ON while the port is being brought up.
option(R6V_DEPURACION "Debug modes: ZL + ZR shortcuts, telemetria.flag" ON)
target_compile_definitions(r6v PRIVATE R6V_DEPURACION=$<BOOL:${R6V_DEPURACION}>)

if(REXGLUE_PLATFORM_SWITCH)
    # Homebrew Menu icon: the game's own title image from YOUR default.xex when tools/make_icon.py has made
    # assets/icon.jpg (never committed); otherwise res/icon.jpg, ours, with nothing from the game.
    option(R6V_ICON_DEL_DISCO "Homebrew menu icon from your own disc (assets/icon.jpg)" ON)
    set(R6V_ICON "${CMAKE_CURRENT_SOURCE_DIR}/res/icon.jpg")
    if(R6V_ICON_DEL_DISCO AND EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/assets/icon.jpg")
        set(R6V_ICON "${CMAKE_CURRENT_SOURCE_DIR}/assets/icon.jpg")
    endif()
    message(STATUS "r6v: icon ${R6V_ICON}")
    rexglue_switch_add_nro(r6v
        NAME "Rainbow Six: Vegas"
        AUTHOR "ipungsx"
        VERSION "${R6V_VERSION}"
        ICON "${R6V_ICON}")
endif()

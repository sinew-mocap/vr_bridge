# vr_bridge/ — the VR PoseSink hexagon (presents body poses to SteamVR as Vive
# trackers, and reads the HMD/hand poses back out as OSC).
#   core/      neutral tracked-device domain (tracker table, 6DOF pose, /vr OSC)
#   ports/     two source/sink pipes: pose-source -> device-sink (body -> VR) and
#              hmd-source -> vr-osc-sink (VR -> /vr OSC) — how it changes the world
#   adapters/  the OpenVR-specific code (driver_sinew, hmd_reader, vr_devices, the
#              openvr_api stub loader)
#   thirdparty/ openvr (auto-fetched; license)
#
# Reader tools (hmd_reader, vr_devices) have NO external header dependency: they
# use adapters/openvr_min.h (our minimal client decls) + the generate_stubs
# loader for openvr_api.dll. They always build.  The driver (driver_sinew)
# implements OpenVR's ITrackedDeviceServerDriver — that's the real
# openvr_driver.h, auto-fetched on demand (never committed; license).

# Standalone-build entry (cloned side-by-side in ~/); a no-op under the superbuild.
if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
    cmake_minimum_required(VERSION 3.19)
    project(vr_bridge C CXX)
    set(CMAKE_CXX_STANDARD 17)
    set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
    option(SINEW_TESTS "Build the cluster's unit/property tests" OFF)
    if(SINEW_TESTS)
        enable_testing()
    endif()
endif()

# core/ — the neutral tracked-device domain (no OpenVR).  Adapters link it.
add_library(vr_bridge_core STATIC core/vr_trackers.c)
target_include_directories(vr_bridge_core PUBLIC core ports)

set(OPENVR_HEADERS "${CMAKE_CURRENT_SOURCE_DIR}/thirdparty/openvr")

set(_reader_inc
    "${CMAKE_CURRENT_SOURCE_DIR}/adapters/compat"  # dlfcn.h shim (must precede system)
    "${CMAKE_CURRENT_SOURCE_DIR}/adapters"         # openvr_min.h
    "${CMAKE_CURRENT_SOURCE_DIR}/core"             # vr_trackers.h (neutral domain)
    "${CMAKE_CURRENT_SOURCE_DIR}/ports"            # pose-source/device-sink + hmd-source/vr-osc-sink
    "${CMAKE_CURRENT_SOURCE_DIR}/..")              # "vr_bridge/adapters/gen/openvr_api_stubs.h"

add_executable(hmd_reader adapters/hmd_reader.cpp adapters/gen/openvr_api_stubs.cc)
target_include_directories(hmd_reader PRIVATE ${_reader_inc})
add_executable(vr_devices adapters/vr_devices.cpp adapters/gen/openvr_api_stubs.cc)
target_include_directories(vr_devices PRIVATE ${_reader_inc})
foreach(t hmd_reader vr_devices)
    if(WIN32)
        target_link_libraries(${t} PRIVATE ws2_32)
    endif()
    if(MINGW)
        target_link_options(${t} PRIVATE -static)
    endif()
endforeach()

# Driver — auto-fetch the OpenVR driver header if absent (no manual step, nothing
# committed). On Windows x64 MinGW builds a vrserver-loadable DLL.
if(NOT EXISTS "${OPENVR_HEADERS}/openvr_driver.h" AND WIN32)
    message(STATUS "driver_sinew: fetching OpenVR headers...")
    execute_process(COMMAND powershell -NoProfile -ExecutionPolicy Bypass
        -File "${CMAKE_CURRENT_SOURCE_DIR}/adapters/fetch_openvr_headers.ps1")
endif()
if(WIN32 AND EXISTS "${OPENVR_HEADERS}/openvr_driver.h")  # vrserver DLL (winsock2/win64) — Windows only
    add_library(driver_sinew SHARED adapters/driver_sinew/driver_sinew.cpp)
    target_include_directories(driver_sinew PRIVATE "${OPENVR_HEADERS}")
    target_link_libraries(driver_sinew PRIVATE vr_bridge_core)  # the neutral core (tracker table, port)
    set_target_properties(driver_sinew PROPERTIES
        RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/driver_sinew/bin/win64"
        PREFIX "")  # vrserver expects driver_sinew.dll (no 'lib' prefix)
    if(WIN32)
        target_link_libraries(driver_sinew PRIVATE ws2_32)
    endif()
    if(MINGW)
        target_link_options(driver_sinew PRIVATE -static-libgcc -static-libstdc++)
    endif()
    add_custom_command(TARGET driver_sinew POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy
            "${CMAKE_CURRENT_SOURCE_DIR}/adapters/driver_sinew/driver.vrdrivermanifest"
            "${CMAKE_BINARY_DIR}/driver_sinew/driver.vrdrivermanifest")
else()
    message(STATUS "driver_sinew skipped (no openvr_driver.h)")
endif()

# ── Unit tests (opt-in: -DSINEW_TESTS=ON) ────────────────────────────────────
if(SINEW_TESTS)
    add_executable(vr_bridge_test tests/test_vr_trackers.cpp)
    target_link_libraries(vr_bridge_test PRIVATE vr_bridge_core)
    add_test(NAME vr_bridge_vr_trackers COMMAND vr_bridge_test)
endif()

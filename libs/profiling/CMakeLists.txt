# SPDX-License-Identifier: GPL-3.0-or-later

# error_journaling::profiling: Tracy's zones and the switch that starts the profiler (docs/profiling.md). With
# ICL_ENABLE_TRACY on the zones are Tracy's and profiling::start() starts its client; with it off they are empty and
# Tracy need not be installed. The choice is a directory and a source file, not a macro: tracy/ or none/ for
# error_journaling/profiling/zones.hpp, control_tracy.cpp or control_none.cpp.
#
# This is the only part of the application that may use the network (tools/ci/check_no_network.py).
if(ICL_ENABLE_TRACY AND NOT ICL_TRACY_IN_PROCESS)
    # Network: only for the addresses that the Developer page shows. Qt QML links it in any case.
    find_package(Qt6 6.8 REQUIRED COMPONENTS Core Network)
    set(profiling_variant tracy)
    set(profiling_sources src/control_tracy.cpp src/network_addresses.cpp src/network_addresses.hpp)
else()
    set(profiling_variant none)
    set(profiling_sources src/control_none.cpp)
endif()

add_library(ej_profiling STATIC ${profiling_sources})
add_library(error_journaling::profiling ALIAS ej_profiling)
target_include_directories(ej_profiling
    PUBLIC
        "$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>"
        "$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/${profiling_variant}>")
target_compile_features(ej_profiling PUBLIC cxx_std_23)
# icl::tracy is PUBLIC: the zones of a target that links this one are Tracy's macros, and need its headers and its
# definitions (the ones the client was built with come from Tracy::TracyClient itself; cmake/ports/tracy).
target_link_libraries(ej_profiling
    PUBLIC icl::tracy
    PRIVATE icl::warnings icl::hardening icl::coverage)
if(profiling_variant STREQUAL "tracy")
    target_link_libraries(ej_profiling PRIVATE Qt6::Core Qt6::Network)
endif()

if(ERROR_JOURNALING_BUILD_TESTS)
    add_subdirectory(tests)
endif()

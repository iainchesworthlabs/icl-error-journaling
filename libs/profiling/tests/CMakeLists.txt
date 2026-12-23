# SPDX-License-Identifier: GPL-3.0-or-later
add_executable(ej_profiling_tests test_profiling.cpp)
target_link_libraries(ej_profiling_tests
    PRIVATE ej_profiling Catch2::Catch2WithMain icl::warnings icl::coverage)
if(ICL_ENABLE_TRACY AND NOT ICL_TRACY_IN_PROCESS)
    # The filter of the addresses is private to the library.
    target_sources(ej_profiling_tests PRIVATE test_network_addresses.cpp)
    target_include_directories(ej_profiling_tests PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/../src")
    target_link_libraries(ej_profiling_tests PRIVATE Qt6::Core Qt6::Network)
endif()
ej_discover_tests(ej_profiling_tests PROPERTIES LABELS unit)

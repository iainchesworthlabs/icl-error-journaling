# SPDX-License-Identifier: GPL-3.0-or-later
# The tests of ej_desktop: Catch2 cases with real files, real windows of the offscreen platform and real signals. Each file
# test_*.cpp here is picked up, and so are the files for one kind of system in platform/<posix|macos|linux|windows>/.

find_package(Qt6 6.9 REQUIRED COMPONENTS Gui Test)

file(GLOB ej_desktop_test_sources CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/test_*.cpp")
foreach(platform IN LISTS ej_desktop_platforms)
    file(GLOB ej_desktop_platform_tests CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/platform/${platform}/*.cpp")
    list(APPEND ej_desktop_test_sources ${ej_desktop_platform_tests})
endforeach()
add_executable(ej_desktop_tests main.cpp ${ej_desktop_test_sources})
target_link_libraries(ej_desktop_tests
    PRIVATE ej_desktop Qt6::Gui Qt6::Test Catch2::Catch2 icl::warnings icl::coverage)

set(ej_desktop_test_properties "")
if(ICL_SANITIZERS MATCHES "thread")
    # The prebuilt Qt libraries are not instrumented; the file says why.
    set(ej_desktop_test_properties
        ENVIRONMENT "TSAN_OPTIONS=suppressions=${PROJECT_SOURCE_DIR}/tools/sanitizers/tsan.supp")
endif()
ej_discover_tests(ej_desktop_tests PROPERTIES LABELS integration TIMEOUT 60 ${ej_desktop_test_properties})

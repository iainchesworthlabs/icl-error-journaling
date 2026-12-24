# SPDX-License-Identifier: GPL-3.0-or-later
cmake_minimum_required(VERSION 4.0)

list(APPEND CMAKE_MODULE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/cmake/icl" "${CMAKE_CURRENT_SOURCE_DIR}/cmake")

# Chooses the vcpkg checkout for this configure. Must run before project().
include(IclVcpkgRoot)
icl_resolve_vcpkg("${CMAKE_CURRENT_SOURCE_DIR}" ERROR_JOURNALING)

project(error_journaling
    VERSION 1.0.1
    DESCRIPTION "An iPhone app for logging errors during software and hardware testing sessions through the day and sharing the log"
    HOMEPAGE_URL "https://github.com/iainchesworthlabs/icl-error-journaling"
    LANGUAGES CXX)

set(ICL_PROJECT_PREFIX ERROR_JOURNALING)

# The application id on Android and the bundle identifier on iOS: com.iainchesworthlabs.<app>, the App ID registered with
# Apple and what the provisioning profile names. Defined once; the iOS workflows repeat it as BUNDLE_ID and
# apps/app/packaging/ios/verify_app.sh checks that the two agree.
set(ERROR_JOURNALING_APPLICATION_ID "com.iainchesworthlabs.fieldtest")
set(ERROR_JOURNALING_DISPLAY_NAME "Field Test")

# The iOS bridge (libs/ios_bridge/src/platform/ios) and the Mac's share menu (apps/app/src/desktop/platform/macos) are
# Objective-C++.
if(APPLE)
    enable_language(OBJCXX)
endif()

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# Sanitizers apply to every target, so they are configured first.
include(IclSanitizers)
include(IclWarnings)
include(IclHardening)
include(IclTracy)
include(IclCoverage)
include(IclPlatform)
include(IclQtApp)

# MSVC 14.52 reports C4864 (a missing 'template' keyword) in the code that qmlcachegen of Qt 6.12 writes. The flag goes only on
# generated files: icl_relax_generated_warnings() reads this variable at the end of each directory.
if(CMAKE_CXX_COMPILER_ID STREQUAL "MSVC")
    list(APPEND ICL_WARNINGS_OFF_FLAG "/wd4864")
endif()

option(ERROR_JOURNALING_BUILD_TESTS "Build the tests" ON)
option(ERROR_JOURNALING_BUILD_APP "Build the Qt Quick application (the iPhone application on iOS, a desktop program elsewhere)" ON)

if(ERROR_JOURNALING_BUILD_TESTS)
    include(CTest)
    find_package(Catch2 3 CONFIG REQUIRED)
    include(Catch)
    # Puts the Qt DLLs on PATH for the tests on Windows; see the file.
    include(EjQtTestEnvironment)
endif()

# Qt writes the support files of its deploy step once, for the first directory that finds Qt. The libraries find Qt Core
# only, and the installed tree of the desktop program then stops at "Unknown CMake command qt6_deploy_qml_imports". So the
# desktop finds the modules of the application here, before the libraries. A phone has no install step.
if(ERROR_JOURNALING_BUILD_APP AND NOT IOS AND NOT ANDROID)
    find_package(Qt6 6.9 REQUIRED COMPONENTS Core Quick Sql)
endif()

# First: every other library has the profiler's zones.
add_subdirectory(libs/profiling)
add_subdirectory(libs/core)
add_subdirectory(libs/storage)
add_subdirectory(libs/ios_bridge)

if(ERROR_JOURNALING_BUILD_APP)
    add_subdirectory(apps/app)
endif()

# The desktop tool that makes the one-year dataset for the device measurements (Stage 5, M1). Not built for a device.
if(ERROR_JOURNALING_BUILD_TESTS AND NOT IOS)
    add_subdirectory(tools/dataset)
endif()

# The desktop tool that draws the launch image from the skeleton of the Log screen and checks it (Stage 5, 5.8). It needs the
# QML of the application and Qt Quick, so it is built where the application's tests are.
if(ERROR_JOURNALING_BUILD_TESTS AND ERROR_JOURNALING_BUILD_APP AND NOT IOS)
    add_subdirectory(tools/launch_image)
endif()

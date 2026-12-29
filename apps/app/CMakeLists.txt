# SPDX-License-Identifier: GPL-3.0-or-later
# The application. On iOS Xcode builds the bundle, on Android Gradle builds the package, and on Windows and Linux CPack makes
# the packages of packaging/desktop.cmake. On a Mac it is a desktop program for iterating on the user interface.

# Sql: ej_storage links Qt Sql privately and a static library's dependencies have to be declared where it is linked.
# GuiPrivate: QRhi, for the GPU's time of a frame (src/profiling/frame_profiler.cpp).
find_package(Qt6 6.9 REQUIRED COMPONENTS Core GuiPrivate Quick Sql)
qt_standard_project_setup(REQUIRES 6.9)

# The view-model layer: the thin QObject layer between the core and storage on one side
# and QML on the other. A static library, so that ej_app links it and the tests can too (an executable cannot be linked).
# It links no Qt Quick and no QtGui, so its tests run without a display. The sources are found by a glob, as in
# libs/ios_bridge, so that a work package adds its files without editing this file: a new file in src/viewmodel is
# compiled and, when it has Q_OBJECT, moc'd, with no change here (CONFIGURE_DEPENDS re-runs the glob at build time).
file(GLOB ej_viewmodel_sources CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/src/viewmodel/*.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/viewmodel/*.hpp")
add_library(ej_viewmodel STATIC ${ej_viewmodel_sources})
add_library(error_journaling::viewmodel ALIAS ej_viewmodel)
# Headers are included as "viewmodel/<name>.hpp".
target_include_directories(ej_viewmodel PUBLIC "$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/src>")
target_compile_features(ej_viewmodel PUBLIC cxx_std_23)
target_link_libraries(ej_viewmodel
    PUBLIC ej_core ej_storage ej_ios_bridge Qt6::Core
    PRIVATE ej_profiling icl::warnings icl::hardening icl::coverage)
icl_relax_generated_warnings(ej_viewmodel)

# The composition root (Stage 3, 3.11): AppRoot builds the services and wires them, and start_sqlite_storage opens the
# real store. QtCore only, so the headless tests build the app the way main.cpp does (tests/viewmodel/support/rig.hpp).
set(ej_storage_platform default)
if(EMSCRIPTEN)
    set(ej_storage_platform wasm)
endif()
add_library(ej_app_root STATIC
    src/app_root.cpp
    src/app_root.hpp
    src/storage_thread.hpp
    "src/platform/${ej_storage_platform}/storage_thread.cpp")
add_library(error_journaling::app_root ALIAS ej_app_root)
target_include_directories(ej_app_root PUBLIC "$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/src>")
target_compile_features(ej_app_root PUBLIC cxx_std_23)
target_link_libraries(ej_app_root
    PUBLIC ej_viewmodel ej_core ej_storage ej_ios_bridge Qt6::Core
    PRIVATE ej_profiling icl::warnings icl::hardening icl::coverage)
icl_relax_generated_warnings(ej_app_root)

# What a computer leaves to the application and a phone does not: one running copy, the end of the session, the day that
# turns under an open window, and the place of the window. A library, so that its tests can link it.
set(ej_shell_platform mobile)
if(EMSCRIPTEN)
    set(ej_shell_platform wasm)
elseif(NOT IOS AND NOT ANDROID)
    set(ej_shell_platform desktop)
    # The directories of src/desktop/platform and tests/desktop/platform: one for the system, and posix/ for what the Mac
    # and Linux have in common.
    set(ej_desktop_platforms ${ICL_PLATFORM})
    if(NOT ICL_PLATFORM STREQUAL "windows")
        list(APPEND ej_desktop_platforms posix)
    endif()
    find_package(Qt6 6.9 REQUIRED COMPONENTS Gui)
    file(GLOB ej_desktop_sources CONFIGURE_DEPENDS
        "${CMAKE_CURRENT_SOURCE_DIR}/src/desktop/*.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/desktop/*.hpp")
    foreach(platform IN LISTS ej_desktop_platforms)
        file(GLOB ej_desktop_platform_sources CONFIGURE_DEPENDS
            "${CMAKE_CURRENT_SOURCE_DIR}/src/desktop/platform/${platform}/*.cpp"
            "${CMAKE_CURRENT_SOURCE_DIR}/src/desktop/platform/${platform}/*.mm")
        list(APPEND ej_desktop_sources ${ej_desktop_platform_sources})
    endforeach()
    add_library(ej_desktop STATIC ${ej_desktop_sources})
    add_library(error_journaling::desktop ALIAS ej_desktop)
    target_include_directories(ej_desktop PUBLIC "$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/src>")
    target_compile_features(ej_desktop PUBLIC cxx_std_23)
    target_link_libraries(ej_desktop
        PUBLIC ej_storage ej_ios_bridge Qt6::Gui
        PRIVATE ej_viewmodel ej_profiling icl::warnings icl::hardening icl::coverage)
    icl_relax_generated_warnings(ej_desktop)
    if(ICL_PLATFORM STREQUAL "macos")
        # Objective-C++ with reference counting, for the share menu.
        set_source_files_properties("${CMAKE_CURRENT_SOURCE_DIR}/src/desktop/platform/macos/share_menu.mm"
            PROPERTIES COMPILE_OPTIONS -fobjc-arc)
        target_link_libraries(ej_desktop
            PRIVATE "$<LINK_LIBRARY:FRAMEWORK,AppKit>" "$<LINK_LIBRARY:FRAMEWORK,UniformTypeIdentifiers>")
    endif()
endif()

# Where the data is kept, and how the arguments are read, differ on Windows only.
set(ej_app_platform default)
if(ICL_PLATFORM STREQUAL "windows")
    set(ej_app_platform windows)
endif()
# qt_clipboard needs QtGui (Qt6::Quick brings it), which ej_viewmodel and ej_app_root do not link.
qt_add_executable(ej_app
    src/main.cpp
    src/data_folder.hpp
    "src/platform/${ej_app_platform}/data_folder.cpp"
    src/program_arguments.hpp
    "src/platform/${ej_app_platform}/program_arguments.cpp"
    src/profiling/frame_profiler.cpp
    src/profiling/frame_profiler.hpp
    src/qt_clipboard.cpp
    src/qt_clipboard.hpp
    src/shell_behaviour.hpp
    "src/platform/${ej_shell_platform}/shell_behaviour.cpp")
if(TARGET ej_desktop)
    target_link_libraries(ej_app PRIVATE ej_desktop)
endif()
# 0 or 1, read as a value (main.cpp), never by #if.
target_compile_definitions(ej_app PRIVATE EJ_DEBUG_BUILD=$<CONFIG:Debug>)
# The executable is named error-journaling while the target is ej_app. The Windows and Linux packages name it field-test
# (packaging/windows.cmake, packaging/linux.cmake).
set_target_properties(ej_app PROPERTIES OUTPUT_NAME error-journaling)

# QML is compiled ahead of time by qmlcachegen. The URI must differ from the executable name: the module gets a
# directory of that name in the build tree, and on a case-insensitive file system (macOS, Windows) two names that differ
# only in case are the same path.
include("${CMAKE_CURRENT_SOURCE_DIR}/qml/qml_files.cmake")
ej_collect_qml_files(ej_qml_files)
qt_add_qml_module(ej_app
    URI ErrorJournalingApp
    VERSION 1.0
    QML_FILES ${ej_qml_files})

target_link_libraries(ej_app
    PRIVATE ej_app_root ej_viewmodel ej_core ej_storage ej_ios_bridge ej_qml_bridge ej_profiling Qt6::GuiPrivate Qt6::Quick icl::warnings icl::hardening icl::coverage)
# qmlcachegen, rcc and moc write C++ files that the strict warning set rejects with some compilers.
icl_relax_generated_warnings(ej_app)

if(IOS)
    # The App Intent and the Lock Screen widget. Here and not in ios.cmake: a script test includes that file, and a script
    # cannot enable a language.
    enable_language(Swift)
    include("${CMAKE_CURRENT_SOURCE_DIR}/packaging/ios.cmake")
    ej_configure_ios_app(ej_app)
elseif(ANDROID)
    include("${CMAKE_CURRENT_SOURCE_DIR}/packaging/android.cmake")
    ej_configure_android_app(ej_app)
elseif(EMSCRIPTEN)
    include("${CMAKE_CURRENT_SOURCE_DIR}/packaging/browser.cmake")
    ej_configure_browser_app(ej_app)
else()
    # What is installed, and the Windows and Linux packages.
    include("${CMAKE_CURRENT_SOURCE_DIR}/packaging/desktop.cmake")
    ej_configure_desktop_app(ej_app)
    ej_configure_desktop_package()
endif()

# The About page's build-time facts: the commit and date, and the licences of what the program links,
# generated from the real link line. After the iOS block, which defines the build number.
include(EjAbout)
ej_add_about_data(ej_app)

if(ERROR_JOURNALING_BUILD_TESTS)
    # The tests of the view-model layer (unit, integration, perf), in tests/viewmodel.
    add_subdirectory(tests/viewmodel)

    set(ej_app_test_environment QT_QPA_PLATFORM=offscreen QT_QUICK_BACKEND=software QSG_RENDER_LOOP=basic)
    if(ICL_SANITIZERS MATCHES "thread")
        # The prebuilt Qt libraries are not instrumented; the file says why.
        list(APPEND ej_app_test_environment
            "TSAN_OPTIONS=suppressions=${PROJECT_SOURCE_DIR}/tools/sanitizers/tsan.supp")
    endif()

    # The tests of what a computer leaves to the application, in tests/desktop.
    if(TARGET ej_desktop)
        add_subdirectory(tests/desktop)
    endif()

    # The tests of the QML, in tests/ui.
    add_subdirectory(tests/ui)

    # Starts the real application without a display, waits for the first frame and exits.
    # It opens a real store, so it is given a folder of its own and leaves the person's data alone.
    add_test(NAME app.smoke COMMAND ej_app --smoke-test --data-dir "${CMAKE_CURRENT_BINARY_DIR}/smoke-data")
    set_tests_properties(app.smoke PROPERTIES LABELS ui TIMEOUT 60 ENVIRONMENT "${ej_app_test_environment}")

    # The signing identity is the distribution certificate unless the build is told otherwise (a script test: nothing
    # here configures for iOS).
    add_test(NAME ios.signing_identity
        COMMAND ${CMAKE_COMMAND} -DIOS_CMAKE=${CMAKE_CURRENT_SOURCE_DIR}/packaging/ios.cmake
                -P ${CMAKE_CURRENT_SOURCE_DIR}/tests/check_signing_identity.cmake)
    set_tests_properties(ios.signing_identity PROPERTIES LABELS unit TIMEOUT 30)

    # The Android version code: worked out from the project version, or the release workflow's run number, and a code
    # Play would refuse stops the configure (script tests: nothing here configures for Android).
    add_test(NAME android.version_code
        COMMAND ${CMAKE_COMMAND} -DANDROID_CMAKE=${CMAKE_CURRENT_SOURCE_DIR}/packaging/android.cmake
                -P ${CMAKE_CURRENT_SOURCE_DIR}/tests/check_android_version_code.cmake)
    set_tests_properties(android.version_code PROPERTIES LABELS unit TIMEOUT 30)
    foreach(bad IN ITEMS abc 0 2100000001)
        add_test(NAME android.version_code_refused.${bad}
            COMMAND ${CMAKE_COMMAND} -DANDROID_CMAKE=${CMAKE_CURRENT_SOURCE_DIR}/packaging/android.cmake -DGIVEN=${bad}
                    -P ${CMAKE_CURRENT_SOURCE_DIR}/tests/check_android_version_code.cmake)
        set_tests_properties(android.version_code_refused.${bad} PROPERTIES LABELS unit TIMEOUT 30 WILL_FAIL TRUE)
    endforeach()

    # The version and the help are answered without a window system: the platform plugin is one that does not exist.
    add_test(NAME app.version COMMAND ej_app --version)
    set_tests_properties(app.version PROPERTIES
        LABELS ui
        TIMEOUT 30
        ENVIRONMENT "QT_QPA_PLATFORM=there-is-no-such-plugin"
        PASS_REGULAR_EXPRESSION "^field-test [0-9]+\\.[0-9]+\\.[0-9]+")

    # ej_app links Qt Quick; on Windows both programs need the Qt DLLs on PATH (cmake/EjQtTestEnvironment.cmake).
    ej_qt_test_environment(app.smoke app.version)
endif()

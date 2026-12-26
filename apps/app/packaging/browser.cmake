# SPDX-License-Identifier: GPL-3.0-or-later
# The trial in a browser (docs/plan/desktop.md, "The trial in the browser"). Included by apps/app/CMakeLists.txt when the
# build is for WebAssembly.

function(ej_configure_browser_app target)
    target_sources(${target} PRIVATE
        "${CMAKE_CURRENT_SOURCE_DIR}/src/platform/wasm/browser_files.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/platform/wasm/browser_files.hpp")

    # The setup that each visit starts with (src/platform/wasm/shell_behaviour.cpp).
    qt_add_resources(${target} ej_trial_setup
        PREFIX "/trial"
        BASE "${PROJECT_SOURCE_DIR}/config"
        FILES "${PROJECT_SOURCE_DIR}/config/sample-config.json")
    # Qt links every style of Qt Quick Controls into a static program, because QtQuick.Controls may choose one when it
    # starts. The application uses Basic only, and the others are a large part of the download. Qt adds the QML plugins
    # here and not at the end of the directory, so that they can be taken out again.
    qt_import_qml_plugins(${target})
    get_target_property(libraries ${target} LINK_LIBRARIES)
    list(FILTER libraries EXCLUDE REGEX "qtquickcontrols2(fluentwinui3|fusion|imagine|material|universal)style")
    set_target_properties(${target} PROPERTIES LINK_LIBRARIES "${libraries}")

    # The folder that the site serves: the page, and the program compressed.
    find_program(ej_python NAMES python3 python NO_CMAKE_FIND_ROOT_PATH REQUIRED)
    set(tools "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/browser")
    add_custom_target(ej_trial ALL
        COMMAND "${ej_python}" "${tools}/assemble.py"
            --program "$<TARGET_FILE_DIR:${target}>/$<TARGET_FILE_BASE_NAME:${target}>" --out "${CMAKE_BINARY_DIR}/trial"
        COMMENT "Collecting the trial into ${CMAKE_BINARY_DIR}/trial"
        VERBATIM)
    add_dependencies(ej_trial ${target})
endfunction()

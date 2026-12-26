# SPDX-License-Identifier: GPL-3.0-or-later
# The trial in a browser (docs/plan/desktop.md, "The trial in the browser"). Included by apps/app/CMakeLists.txt when the
# build is for WebAssembly.

function(ej_configure_browser_app target)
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
endfunction()

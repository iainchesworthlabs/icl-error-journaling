# SPDX-License-Identifier: GPL-3.0-or-later
# What makes the application a Windows program: its name, icon and version resource, what is installed, and the NSIS
# installer (docs/building.md, "Desktop packages"). Included by packaging/desktop.cmake.

set(ERROR_JOURNALING_WINDOWS_PACKAGING_DIR "${CMAKE_CURRENT_LIST_DIR}/windows")

function(ej_configure_windows_app target)
    # The project's languages are C++ only; a resource file needs the resource compiler.
    enable_language(RC)
    set(ej_icon "${ERROR_JOURNALING_WINDOWS_PACKAGING_DIR}/field-test.ico")
    set(resource "${CMAKE_CURRENT_BINARY_DIR}/packaging/field-test.rc")
    configure_file("${ERROR_JOURNALING_WINDOWS_PACKAGING_DIR}/field-test.rc.in" "${resource}" @ONLY)
    set_source_files_properties("${resource}" PROPERTIES OBJECT_DEPENDS "${ej_icon}")
    target_sources(${target} PRIVATE "${resource}")

    # WIN32_EXECUTABLE: no console window beside the application's.
    set_target_properties(${target} PROPERTIES OUTPUT_NAME field-test WIN32_EXECUTABLE ON)

    icl_install_qt_app(${target}
        BUNDLE_IDENTIFIER ${ERROR_JOURNALING_APPLICATION_ID}
        DISPLAY_NAME "${ERROR_JOURNALING_DISPLAY_NAME}"
        NOTICE_EXCLUDE catch2)

    # Not used: the network, and every database but SQLite, which is the store.
    install(CODE "
        foreach(root IN ITEMS bin plugins bin/plugins)
            set(folder \"\$ENV{DESTDIR}\${CMAKE_INSTALL_PREFIX}/\${root}\")
            file(REMOVE_RECURSE \"\${folder}/tls\" \"\${folder}/networkinformation\")
            file(GLOB drivers \"\${folder}/sqldrivers/*.dll\")
            list(FILTER drivers EXCLUDE REGEX \"/qsqlite[.]dll$\")
            if(drivers)
                file(REMOVE \${drivers})
            endif()
        endforeach()")

    # The C++ runtime goes beside the program. windeployqt copies Microsoft's 25 MB installer of it instead, which nothing
    # would run.
    set(CMAKE_INSTALL_SYSTEM_RUNTIME_DESTINATION bin)
    set(CMAKE_INSTALL_UCRT_LIBRARIES OFF)
    include(InstallRequiredSystemLibraries)
    install(CODE "
        file(GLOB redistributables \"\$ENV{DESTDIR}\${CMAKE_INSTALL_PREFIX}/bin/vc_redist*.exe\")
        if(redistributables)
            file(REMOVE \${redistributables})
        endif()")
endfunction()

# A macro: CPack reads its variables from the scope that includes CPack.
macro(ej_configure_windows_package)
    set(CPACK_GENERATOR NSIS)
    file(TO_NATIVE_PATH "${ERROR_JOURNALING_WINDOWS_PACKAGING_DIR}/field-test.ico" ej_native_icon)
    set(CPACK_NSIS_PACKAGE_NAME "${CPACK_PACKAGE_NAME}")
    set(CPACK_NSIS_DISPLAY_NAME "${CPACK_PACKAGE_NAME}")
    set(CPACK_NSIS_MUI_ICON "${ej_native_icon}")
    set(CPACK_NSIS_MUI_UNIICON "${ej_native_icon}")
    set(CPACK_NSIS_INSTALLED_ICON_NAME "bin\\field-test.exe")
    set(CPACK_NSIS_URL_INFO_ABOUT "${PROJECT_HOMEPAGE_URL}")
    set(CPACK_NSIS_HELP_LINK "${PROJECT_HOMEPAGE_URL}")
    set(CPACK_NSIS_CONTACT "${CPACK_PACKAGE_CONTACT}")
    # An update replaces the installed version. The data is in %LOCALAPPDATA% and neither step touches it.
    set(CPACK_NSIS_ENABLE_UNINSTALL_BEFORE_INSTALL ON)
    set(CPACK_NSIS_MODIFY_PATH OFF)
    # A setup file opens in the application.
    file(READ "${ERROR_JOURNALING_WINDOWS_PACKAGING_DIR}/install-commands.nsi" CPACK_NSIS_EXTRA_INSTALL_COMMANDS)
    file(READ "${ERROR_JOURNALING_WINDOWS_PACKAGING_DIR}/uninstall-commands.nsi" CPACK_NSIS_EXTRA_UNINSTALL_COMMANDS)
    # The Start menu entry.
    set(CPACK_PACKAGE_EXECUTABLES field-test "${CPACK_PACKAGE_NAME}")
endmacro()

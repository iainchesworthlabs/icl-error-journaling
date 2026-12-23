# SPDX-License-Identifier: GPL-3.0-or-later
# The desktop packages: a Windows installer, and a .deb, .rpm and .tar.gz for Linux. Included by apps/app/CMakeLists.txt when
# the build is not for a phone. macOS has the installed bundle only; its package is the App Store's (docs/plan/desktop.md).
#
#   cmake --build --preset <preset> && cpack --config build/<preset>/CPackConfig.cmake

set(EJ_PUBLISHER "Iain Chesworth Labs")
include("${CMAKE_CURRENT_LIST_DIR}/windows.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/linux.cmake")

function(ej_configure_desktop_app target)
    if(ICL_PLATFORM STREQUAL "windows")
        ej_configure_windows_app(${target})
    elseif(ICL_PLATFORM STREQUAL "linux")
        ej_configure_linux_app(${target})
    else()
        icl_install_qt_app(${target}
            BUNDLE_IDENTIFIER ${ERROR_JOURNALING_APPLICATION_ID}
            DISPLAY_NAME "${ERROR_JOURNALING_DISPLAY_NAME}"
            NOTICE_EXCLUDE catch2)
    endif()
endfunction()

# Call it after every install rule: CPack packs what was declared before it is included.
function(ej_configure_desktop_package)
    if(NOT ICL_PLATFORM MATCHES "^(windows|linux)$")
        return()
    endif()
    string(TOLOWER "${CMAKE_SYSTEM_PROCESSOR}" architecture)
    if(architecture MATCHES "^(amd64|x86_64)$")
        set(architecture x64)
    elseif(architecture MATCHES "^(arm64|aarch64)$")
        set(architecture arm64)
    endif()
    set(CPACK_PACKAGE_NAME "${ERROR_JOURNALING_DISPLAY_NAME}")
    set(CPACK_PACKAGE_VENDOR "${EJ_PUBLISHER}")
    set(CPACK_PACKAGE_CONTACT "${EJ_PUBLISHER} <${PROJECT_HOMEPAGE_URL}/issues>")
    set(CPACK_PACKAGE_DESCRIPTION_SUMMARY "Log errors during software and hardware tests, and share the log")
    set(CPACK_PACKAGE_HOMEPAGE_URL "${PROJECT_HOMEPAGE_URL}")
    set(CPACK_PACKAGE_VERSION "${PROJECT_VERSION}")
    set(CPACK_PACKAGE_INSTALL_DIRECTORY "${ERROR_JOURNALING_DISPLAY_NAME}")
    set(CPACK_PACKAGE_FILE_NAME "FieldTest-${PROJECT_VERSION}-${ICL_PLATFORM}-${architecture}")
    set(CPACK_RESOURCE_FILE_LICENSE "${PROJECT_SOURCE_DIR}/LICENSE")
    set(CPACK_VERBATIM_VARIABLES ON)
    if(ICL_PLATFORM STREQUAL "windows")
        ej_configure_windows_package()
    else()
        ej_configure_linux_package()
    endif()
    include(CPack)
endfunction()

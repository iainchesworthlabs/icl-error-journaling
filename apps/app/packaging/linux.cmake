# SPDX-License-Identifier: GPL-3.0-or-later
# What makes the application a Linux program: its name, what is installed, and the .deb, .rpm and .tar.gz packages
# (docs/building.md, "Desktop packages"). Included by packaging/desktop.cmake.
#
# The program and the Qt it carries are in one private folder, lib/field-test, so that they never meet the Qt of the
# distribution. bin/ has a link to the program, and the desktop entry, the metadata and the icons go to share/.
# That is why icl_install_qt_app, which puts the libraries in the prefix itself, is not used here.
include("${PROJECT_SOURCE_DIR}/cmake/icl/IclNotices.cmake")

set(ERROR_JOURNALING_LINUX_PACKAGING_DIR "${CMAKE_CURRENT_LIST_DIR}/linux")

function(ej_configure_linux_app target)
    set(app_dir lib/field-test)
    set(doc_dir share/doc/field-test)
    set_target_properties(${target} PROPERTIES
        OUTPUT_NAME field-test
        INSTALL_RPATH "$ORIGIN/../lib"
        INSTALL_RPATH_USE_LINK_PATH OFF)

    # Where Qt's deploy script, which runs after this, puts what it copies.
    install(CODE "
        set(QT_DEPLOY_BIN_DIR \"${app_dir}/bin\")
        set(QT_DEPLOY_LIB_DIR \"${app_dir}/lib\")
        set(QT_DEPLOY_PLUGINS_DIR \"${app_dir}/plugins\")
        set(QT_DEPLOY_QML_DIR \"${app_dir}/qml\")")
    install(TARGETS ${target} RUNTIME DESTINATION "${app_dir}/bin")
    qt_generate_deploy_qml_app_script(
        TARGET ${target}
        OUTPUT_SCRIPT deploy_script
        NO_UNSUPPORTED_PLATFORM_ERROR
        NO_TRANSLATIONS
        # Not used: the QML debugger, the network, screens without a window system, and Wayland's client parts (Qt deploys
        # the xcb platform only, so a Wayland session runs the program through XWayland).
        EXCLUDE_PLUGIN_TYPES qmltooling networkinformation tls egldeviceintegrations generic
            wayland-decoration-client wayland-graphics-integration-client wayland-shell-integration
        # The store is SQLite. The GTK theme needs GTK, which not every desktop has; Qt then uses the desktop portal.
        EXCLUDE_PLUGINS qsqlibase qsqlmimer qsqlmysql qsqloci qsqlodbc qsqlpsql qgtk3)
    install(SCRIPT "${deploy_script}")
    install(CODE "
        file(MAKE_DIRECTORY \"\$ENV{DESTDIR}\${CMAKE_INSTALL_PREFIX}/bin\")
        file(CREATE_LINK \"../${app_dir}/bin/field-test\"
            \"\$ENV{DESTDIR}\${CMAKE_INSTALL_PREFIX}/bin/field-test\" SYMBOLIC)")

    string(TIMESTAMP ej_release_date "%Y-%m-%d" UTC)
    set(configured "${CMAKE_CURRENT_BINARY_DIR}/packaging")
    foreach(kind IN ITEMS desktop metainfo.xml mime.xml)
        configure_file("${ERROR_JOURNALING_LINUX_PACKAGING_DIR}/field-test.${kind}.in"
            "${configured}/${ERROR_JOURNALING_APPLICATION_ID}.${kind}" @ONLY)
    endforeach()
    install(FILES "${configured}/${ERROR_JOURNALING_APPLICATION_ID}.desktop" DESTINATION share/applications)
    install(FILES "${configured}/${ERROR_JOURNALING_APPLICATION_ID}.metainfo.xml" DESTINATION share/metainfo)
    install(FILES "${configured}/${ERROR_JOURNALING_APPLICATION_ID}.mime.xml" DESTINATION share/mime/packages
        RENAME "${ERROR_JOURNALING_APPLICATION_ID}.xml")
    foreach(size IN ITEMS 48 64 128 256 512)
        install(FILES "${ERROR_JOURNALING_LINUX_PACKAGING_DIR}/icons/${size}.png"
            DESTINATION "share/icons/hicolor/${size}x${size}/apps"
            RENAME "${ERROR_JOURNALING_APPLICATION_ID}.png")
    endforeach()

    # The licence files, as icl_install_qt_app installs them.
    set(notices "${CMAKE_CURRENT_BINARY_DIR}/field-test-THIRD-PARTY-NOTICES.txt")
    icl_generate_notices(
        OUTPUT "${notices}"
        NAME "${ERROR_JOURNALING_DISPLAY_NAME}"
        QT_VERSION "${Qt6_VERSION}"
        EXCLUDE catch2)
    install(FILES "${notices}" DESTINATION "${doc_dir}" RENAME THIRD-PARTY-NOTICES.txt)
    install(FILES "${PROJECT_SOURCE_DIR}/LICENSE" DESTINATION "${doc_dir}")
    install(DIRECTORY "${PROJECT_SOURCE_DIR}/LICENSES" DESTINATION "${doc_dir}")
    install(CODE "
        include([[${PROJECT_SOURCE_DIR}/cmake/icl/IclNotices.cmake]])
        icl_write_source_info(
            OUTPUT \"\$ENV{DESTDIR}\${CMAKE_INSTALL_PREFIX}/${doc_dir}/SOURCE.txt\"
            NAME [[${ERROR_JOURNALING_DISPLAY_NAME}]]
            VERSION [[${PROJECT_VERSION}]]
            SOURCE_DIR [[${PROJECT_SOURCE_DIR}]]
            URL [[${PROJECT_HOMEPAGE_URL}]]
            QT_VERSION [[${Qt6_VERSION}]])")
endfunction()

# A macro: CPack reads its variables from the scope that includes CPack.
macro(ej_configure_linux_package)
    set(CPACK_GENERATOR TGZ)
    set(CPACK_PACKAGING_INSTALL_PREFIX /usr)
    set(CPACK_STRIP_FILES ON)
    find_program(ERROR_JOURNALING_DPKG_DEB dpkg-deb)
    find_program(ERROR_JOURNALING_RPMBUILD rpmbuild)

    # The package carries Qt, so its dependencies are the system libraries that Qt loads. They are listed here, because the
    # tools that find them would also ask the distribution for the Qt that is in the package. check_desktop_package.py
    # compares the .deb's list with what the files link to.
    if(ERROR_JOURNALING_DPKG_DEB)
        list(APPEND CPACK_GENERATOR DEB)
        set(CPACK_DEBIAN_PACKAGE_NAME field-test)
        set(CPACK_DEBIAN_PACKAGE_SECTION utils)
        set(CPACK_DEBIAN_PACKAGE_MAINTAINER "${CPACK_PACKAGE_CONTACT}")
        set(CPACK_DEBIAN_PACKAGE_SHLIBDEPS OFF)
        string(JOIN ", " CPACK_DEBIAN_PACKAGE_DEPENDS
            libc6 libstdc++6 libgcc-s1 libgl1 libegl1 libopengl0 libfontconfig1 libfreetype6 libglib2.0-0 libdbus-1-3
            libgssapi-krb5-2 libx11-6 libx11-xcb1 libxcb1 libxkbcommon0 libxkbcommon-x11-0 libxcb-cursor0 libxcb-icccm4
            libxcb-image0 libxcb-keysyms1 libxcb-randr0 libxcb-render-util0 libxcb-render0 libxcb-shape0 libxcb-shm0
            libxcb-sync1 libxcb-xfixes0 libxcb-xkb1)
    endif()
    if(ERROR_JOURNALING_RPMBUILD)
        list(APPEND CPACK_GENERATOR RPM)
        set(CPACK_RPM_PACKAGE_NAME field-test)
        set(CPACK_RPM_PACKAGE_LICENSE GPL-3.0-or-later)
        set(CPACK_RPM_PACKAGE_AUTOREQPROV OFF)
        set(CPACK_RPM_DEBUGINFO_PACKAGE OFF)
        string(JOIN ", " CPACK_RPM_PACKAGE_REQUIRES
            glibc libstdc++ libgcc libglvnd-glx libglvnd-egl libglvnd-opengl fontconfig freetype glib2 dbus-libs krb5-libs
            libX11 libX11-xcb libxcb libxkbcommon libxkbcommon-x11 xcb-util-cursor xcb-util-image xcb-util-keysyms
            xcb-util-renderutil xcb-util-wm)
        # Folders that belong to the desktop and not to this package.
        set(CPACK_RPM_EXCLUDE_FROM_AUTO_FILELIST_ADDITION
            /usr/share/applications /usr/share/metainfo /usr/share/mime /usr/share/mime/packages
            /usr/share/icons /usr/share/icons/hicolor)
        foreach(size IN ITEMS 48 64 128 256 512)
            list(APPEND CPACK_RPM_EXCLUDE_FROM_AUTO_FILELIST_ADDITION
                "/usr/share/icons/hicolor/${size}x${size}" "/usr/share/icons/hicolor/${size}x${size}/apps")
        endforeach()
    endif()
endmacro()

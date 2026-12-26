# SPDX-License-Identifier: GPL-3.0-or-later
# What makes the application a Mac program: Field Test.app, sandboxed, as the Mac App Store asks (docs/building.md, "Mac").
# Included by packaging/desktop.cmake.
#
#   cmake --build --preset macos-app-store && cmake --install build/macos-app-store --prefix <folder>
#
# The installed bundle is the application. The one in the build tree has no Qt in it and no sandbox, and is for the tests.
# icl_install_qt_app is not used here: it knows neither the space in the bundle's name nor the signature that comes last.
include("${PROJECT_SOURCE_DIR}/cmake/icl/IclNotices.cmake")

set(ERROR_JOURNALING_MACOS_PACKAGING_DIR "${CMAKE_CURRENT_LIST_DIR}/macos")

# App Store Connect refuses a build whose number is not higher than every earlier one for the same version.
set(ERROR_JOURNALING_MACOS_BUILD_NUMBER "" CACHE STRING "Build number of the Mac application (empty: the project version)")
# "-" is an ad-hoc signature: it needs no certificate, and it carries the entitlements, so the sandbox is on.
set(ERROR_JOURNALING_MACOS_SIGNING_IDENTITY "-" CACHE STRING "Code signing identity of the Mac application (-: ad hoc)")
set(ERROR_JOURNALING_MACOS_PROVISIONING_PROFILE "" CACHE FILEPATH "Provisioning profile that goes into the Mac application, for TestFlight and the App Store (empty: none)")

function(ej_configure_macos_app target)
    if(ERROR_JOURNALING_MACOS_BUILD_NUMBER)
        set(build_number "${ERROR_JOURNALING_MACOS_BUILD_NUMBER}")
    else()
        set(build_number "${PROJECT_VERSION}")
    endif()
    set_target_properties(${target} PROPERTIES
        OUTPUT_NAME field-test
        MACOSX_BUNDLE ON
        MACOSX_BUNDLE_INFO_PLIST "${ERROR_JOURNALING_MACOS_PACKAGING_DIR}/Info.plist.in"
        MACOSX_BUNDLE_BUNDLE_NAME "${ERROR_JOURNALING_DISPLAY_NAME}"
        MACOSX_BUNDLE_GUI_IDENTIFIER "${ERROR_JOURNALING_APPLICATION_ID}"
        MACOSX_BUNDLE_BUNDLE_VERSION "${build_number}"
        MACOSX_BUNDLE_SHORT_VERSION_STRING "${PROJECT_VERSION}"
        MACOSX_BUNDLE_ICON_FILE field-test.icns
        MACOSX_BUNDLE_COPYRIGHT "Copyright (C) Iain Chesworth Labs contributors")

    # The privacy manifest is the iPhone application's: the application is the same and calls the same things.
    set(resources
        "${ERROR_JOURNALING_MACOS_PACKAGING_DIR}/field-test.icns"
        "${ERROR_JOURNALING_MACOS_PACKAGING_DIR}/../ios/PrivacyInfo.xcprivacy")
    target_sources(${target} PRIVATE ${resources})
    set_source_files_properties(${resources} PROPERTIES MACOSX_PACKAGE_LOCATION Resources)

    install(TARGETS ${target} BUNDLE DESTINATION .)
    qt_generate_deploy_qml_app_script(
        TARGET ${target}
        OUTPUT_SCRIPT deploy_script
        NO_UNSUPPORTED_PLATFORM_ERROR
        NO_TRANSLATIONS
        # It leaves out the plugins that Qt knows Apple refuses. The signature is made below, when the bundle is complete.
        DEPLOY_TOOL_OPTIONS -appstore-compliant -no-codesign)
    install(SCRIPT "${deploy_script}")

    set(doc_dir "field-test.app/Contents/Resources/doc")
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

    set(profile_argument "")
    if(ERROR_JOURNALING_MACOS_PROVISIONING_PROFILE)
        set(profile_argument "[[${ERROR_JOURNALING_MACOS_PROVISIONING_PROFILE}]]")
    endif()

    # Last: what the application does not use goes (the QML debugger, the network, databases that are not SQLite), the
    # bundle gets the name that the Finder shows, and then it is signed, which seals what is in it.
    install(CODE "
        set(folder \"\$ENV{DESTDIR}\${CMAKE_INSTALL_PREFIX}\")
        set(plugins \"\${folder}/field-test.app/Contents/PlugIns\")
        file(REMOVE_RECURSE \"\${plugins}/qmltooling\" \"\${plugins}/tls\" \"\${plugins}/networkinformation\")
        file(GLOB drivers \"\${plugins}/sqldrivers/*.dylib\")
        list(FILTER drivers EXCLUDE REGEX \"/libqsqlite\\\\.dylib\$\")
        if(drivers)
            file(REMOVE \${drivers})
        endif()
        set(app \"\${folder}/${ERROR_JOURNALING_DISPLAY_NAME}.app\")
        file(REMOVE_RECURSE \"\${app}\")
        file(RENAME \"\${folder}/field-test.app\" \"\${app}\")
        execute_process(
            COMMAND bash [[${ERROR_JOURNALING_MACOS_PACKAGING_DIR}/sign_app.sh]] \"\${app}\"
                [[${ERROR_JOURNALING_MACOS_SIGNING_IDENTITY}]] [[${ERROR_JOURNALING_MACOS_PACKAGING_DIR}/field-test.entitlements]]
                ${profile_argument}
            COMMAND_ERROR_IS_FATAL ANY)")
endfunction()

# SPDX-License-Identifier: GPL-3.0-or-later
# What makes the application an iPhone program. Included by apps/app/CMakeLists.txt when IOS is set, by the toolchain
# file of Qt's iOS kit (the ios-release and ios-simulator presets).
#
# No `cmake --install`, no CPack and no deploy script: Xcode builds a bundle with Qt linked in statically, from
# packaging/ios/Info.plist.in and the asset catalogue. Unsigned by default, so the build needs no Apple account; a signed
# build is the release workflow's, with the owner's certificate and provisioning profile (docs/releasing.md, "iOS and
# TestFlight"). Nothing here has run on a device: CI builds the bundle and looks inside it (docs/ci.md).

# Captured here: inside a function CMAKE_CURRENT_LIST_DIR is the caller's.
set(ERROR_JOURNALING_PACKAGING_DIR "${CMAKE_CURRENT_LIST_DIR}")

# The build number (CFBundleVersion). TestFlight refuses a build whose number is not higher than every earlier one for the
# same version, so the release workflow gives the number of its run. Empty: the project version.
set(ERROR_JOURNALING_IOS_BUILD_NUMBER "" CACHE STRING "Build number of the iOS application (empty: the project version)")
# The team and the provisioning profile the application is signed with. Both are empty for the unsigned build, and the
# release workflow gives both from the profile it checked.
set(ERROR_JOURNALING_IOS_SIGNING_TEAM "" CACHE STRING "Apple team ID the iOS application is signed for (empty: an unsigned build)")
set(ERROR_JOURNALING_IOS_SIGNING_PROFILE "" CACHE STRING "Name of the provisioning profile the iOS application is signed with (empty: an unsigned build)")

# The identity the application is signed with. The release workflow signs with the distribution certificate, which is the
# default. Instruments cannot profile a distribution-signed build (it lacks get-task-allow), so for the device
# measurements the owner configures "Apple Development" with a development profile (docs/building.md, "Profiling on a
# device").
set(ERROR_JOURNALING_IOS_SIGNING_IDENTITY "Apple Distribution" CACHE STRING "Code signing identity of a signed iOS build")

# The profile of the Lock Screen widget, which is a bundle of its own with an App ID of its own (<application id>.widget). A
# signed build without it leaves the widget out; an unsigned build always has the widget.
set(ERROR_JOURNALING_IOS_WIDGET_SIGNING_PROFILE "" CACHE STRING "Name of the provisioning profile the Lock Screen widget is signed with (empty: a signed build has no widget)")

# The iOS kit's plugin targets that carry no QT_DEFAULT_PLUGIN property: Qt's plugin auto-linking reads it as an operand
# of $<AND:...>, and an empty value is a generate-time error ("Parameters to $<AND> must resolve to either '0' or '1'").
# Only a plugin with no value is given one, with what the desktop kits say: the ones the application needs are linked,
# the rest are opt-in. (A function, so that the targets exist: find_package(Qt6) made them.) Copied from the snake
# repository, which builds the same kit.
function(ej_ios_default_plugins)
    foreach(plugin IN ITEMS
            QDebugMessageServiceFactoryPlugin QGifPlugin QICOPlugin QIOSIntegrationPlugin QJpegPlugin
            QLocalClientConnectionFactoryPlugin QQmlDebugServerFactoryPlugin QQmlDebuggerServiceFactoryPlugin
            QQmlInspectorServiceFactoryPlugin QQmlNativeDebugConnectorFactoryPlugin QQmlNativeDebugServiceFactoryPlugin
            QQmlPreviewServiceFactoryPlugin QQmlProfilerServiceFactoryPlugin QQuickProfilerAdapterFactoryPlugin
            QSCNetworkReachabilityNetworkInformationPlugin QSecureTransportBackendPlugin QSvgIconPlugin QSvgPlugin
            QTcpServerConnectionFactoryPlugin)
        if(TARGET Qt6::${plugin})
            get_target_property(default Qt6::${plugin} QT_DEFAULT_PLUGIN)
            if(default STREQUAL "default-NOTFOUND")
                set_target_properties(Qt6::${plugin} PROPERTIES QT_DEFAULT_PLUGIN "1")
            endif()
        endif()
    endforeach()
    # Opt-in only: the other integrations, and the permission plugins of services the application does not use (no usage
    # text exists for them in Info.plist, so linking one would crash the first time its check ran).
    foreach(plugin IN ITEMS
            QDarwinBluetoothPermissionPlugin QDarwinCalendarPermissionPlugin QDarwinCameraPermissionPlugin
            QDarwinContactsPermissionPlugin QDarwinLocationPermissionPlugin QDarwinMicrophonePermissionPlugin
            QIosOptionalPlugin_NSPhotoLibraryPlugin QMinimalIntegrationPlugin QOffscreenIntegrationPlugin
            QTlsBackendCertOnlyPlugin QTuioTouchPlugin)
        if(TARGET Qt6::${plugin})
            get_target_property(default Qt6::${plugin} QT_DEFAULT_PLUGIN)
            if(default STREQUAL "default-NOTFOUND")
                set_target_properties(Qt6::${plugin} PROPERTIES QT_DEFAULT_PLUGIN "0")
            endif()
        endif()
    endforeach()
endfunction()

# The "Log an error" action (Swift). The files are in the application target and not in a library, because Xcode makes the
# list of a program's actions from the Swift files of its own target.
function(ej_add_ios_intents target)
    target_sources(${target} PRIVATE "${ERROR_JOURNALING_PACKAGING_DIR}/ios/intents/LogErrorIntent.swift")
    set_target_properties(${target} PROPERTIES
        Swift_LANGUAGE_VERSION 5
        # The program stays a C++ one: `main` and the link are Qt's.
        LINKER_LANGUAGE CXX
        XCODE_ATTRIBUTE_SWIFT_OBJC_BRIDGING_HEADER "${PROJECT_SOURCE_DIR}/libs/ios_bridge/src/platform/ios/shortcuts_hooks.h"
        # The target's own options and definitions are for the C++ compiler, and the Swift compiler refuses them. These two
        # take their place.
        XCODE_ATTRIBUTE_OTHER_SWIFT_FLAGS "-warnings-as-errors"
        XCODE_ATTRIBUTE_SWIFT_ACTIVE_COMPILATION_CONDITIONS "FIELD_TEST_APP"
        XCODE_ATTRIBUTE_SWIFT_OPTIMIZATION_LEVEL "-O")
    target_link_libraries(${target} PRIVATE "$<LINK_LIBRARY:FRAMEWORK,AppIntents>")
endfunction()

# The Lock Screen widget: an extension, which is a program with a bundle of its own inside the application's (PlugIns/). It
# links only the system, and shares no data with the application.
function(ej_add_ios_widget app build_number)
    set(widget ej_widget)
    add_executable(${widget} MACOSX_BUNDLE "${ERROR_JOURNALING_PACKAGING_DIR}/ios/widget/LogErrorWidget.swift")
    set_target_properties(${widget} PROPERTIES
        OUTPUT_NAME "error-journaling-widget"
        BUNDLE_EXTENSION appex
        XCODE_PRODUCT_TYPE "com.apple.product-type.app-extension"
        XCODE_EXPLICIT_FILE_TYPE "wrapper.app-extension"
        Swift_LANGUAGE_VERSION 5
        MACOSX_BUNDLE_INFO_PLIST "${ERROR_JOURNALING_PACKAGING_DIR}/ios/widget/Info.plist.in"
        MACOSX_BUNDLE_BUNDLE_NAME "${ERROR_JOURNALING_DISPLAY_NAME}"
        MACOSX_BUNDLE_GUI_IDENTIFIER "${ERROR_JOURNALING_APPLICATION_ID}.widget"
        MACOSX_BUNDLE_BUNDLE_VERSION "${build_number}"
        MACOSX_BUNDLE_SHORT_VERSION_STRING "${PROJECT_VERSION}"
        MACOSX_BUNDLE_COPYRIGHT "Copyright (C) Iain Chesworth Labs contributors"
        XCODE_ATTRIBUTE_PRODUCT_BUNDLE_IDENTIFIER "${ERROR_JOURNALING_APPLICATION_ID}.widget"
        XCODE_ATTRIBUTE_TARGETED_DEVICE_FAMILY "1,2"
        XCODE_ATTRIBUTE_APPLICATION_EXTENSION_API_ONLY "YES"
        XCODE_ATTRIBUTE_SKIP_INSTALL "YES"
        XCODE_ATTRIBUTE_OTHER_SWIFT_FLAGS "-warnings-as-errors"
        XCODE_ATTRIBUTE_SWIFT_OPTIMIZATION_LEVEL "-O")
    target_link_libraries(${widget} PRIVATE "$<LINK_LIBRARY:FRAMEWORK,WidgetKit>" "$<LINK_LIBRARY:FRAMEWORK,SwiftUI>"
        "$<LINK_LIBRARY:FRAMEWORK,AppIntents>")
    # An extension starts in the system's code, not in `main`.
    target_link_options(${widget} PRIVATE "LINKER:-e,_NSExtensionMain")
    if(ERROR_JOURNALING_IOS_SIGNING_TEAM)
        set_target_properties(${widget} PROPERTIES
            XCODE_ATTRIBUTE_CODE_SIGNING_ALLOWED "YES"
            XCODE_ATTRIBUTE_CODE_SIGNING_REQUIRED "YES"
            XCODE_ATTRIBUTE_CODE_SIGN_STYLE "Manual"
            XCODE_ATTRIBUTE_CODE_SIGN_IDENTITY "${ERROR_JOURNALING_IOS_SIGNING_IDENTITY}"
            XCODE_ATTRIBUTE_DEVELOPMENT_TEAM "${ERROR_JOURNALING_IOS_SIGNING_TEAM}"
            XCODE_ATTRIBUTE_PROVISIONING_PROFILE_SPECIFIER "${ERROR_JOURNALING_IOS_WIDGET_SIGNING_PROFILE}")
    endif()
    set_target_properties(${app} PROPERTIES XCODE_EMBED_APP_EXTENSIONS ${widget})
    add_dependencies(${app} ${widget})
endfunction()

# Makes the application target a program of this device.
function(ej_configure_ios_app target)
    if(ERROR_JOURNALING_IOS_BUILD_NUMBER)
        set(build_number "${ERROR_JOURNALING_IOS_BUILD_NUMBER}")
    else()
        set(build_number "${PROJECT_VERSION}")
    endif()
    set(assets "${ERROR_JOURNALING_PACKAGING_DIR}/ios/Assets.xcassets")
    set_target_properties(${target} PROPERTIES
        MACOSX_BUNDLE ON
        MACOSX_BUNDLE_INFO_PLIST "${ERROR_JOURNALING_PACKAGING_DIR}/ios/Info.plist.in"
        MACOSX_BUNDLE_BUNDLE_NAME "${ERROR_JOURNALING_DISPLAY_NAME}"
        MACOSX_BUNDLE_GUI_IDENTIFIER "${ERROR_JOURNALING_APPLICATION_ID}"
        MACOSX_BUNDLE_BUNDLE_VERSION "${build_number}"
        MACOSX_BUNDLE_SHORT_VERSION_STRING "${PROJECT_VERSION}"
        MACOSX_BUNDLE_COPYRIGHT "Copyright (C) Iain Chesworth Labs contributors"
        # iPhone and iPad.
        XCODE_ATTRIBUTE_TARGETED_DEVICE_FAMILY "1,2"
        # The default data protection class of the application's files. Xcode applies it when it signs; an unsigned build
        # only carries the reference, and verify_app.sh --signed checks the signature's entitlements.
        XCODE_ATTRIBUTE_CODE_SIGN_ENTITLEMENTS "${ERROR_JOURNALING_PACKAGING_DIR}/ios/error-journaling.entitlements"
        # The icon set Info.plist.in's CFBundleIconName names; without this Xcode has nothing to compile that slot from and
        # the home screen shows a blank icon.
        XCODE_ATTRIBUTE_ASSETCATALOG_COMPILER_APPICON_NAME "AppIcon")
    # A source path ending in .xcassets is what tells the Xcode generator to compile the catalogue, not copy it.
    target_sources(${target} PRIVATE "${assets}")
    set_source_files_properties("${assets}" PROPERTIES MACOSX_PACKAGE_LOCATION Resources)
    # The privacy manifest, copied to the top of the bundle (an iOS bundle is flat, so Resources is its root). Qt is static
    # here, so the application's manifest declares what Qt calls too (the file says what and why).
    set(privacy_manifest "${ERROR_JOURNALING_PACKAGING_DIR}/ios/PrivacyInfo.xcprivacy")
    target_sources(${target} PRIVATE "${privacy_manifest}")
    set_source_files_properties("${privacy_manifest}" PROPERTIES MACOSX_PACKAGE_LOCATION Resources)
    ej_ios_default_plugins()
    ej_add_ios_intents(${target})

    # Signing, for a build that is signed. They sign the application target alone: signing every Xcode target forces Xcode
    # to sign static libraries and Qt's resource bundles, which have no bundle identifier and were never meant to be signed.
    if(ERROR_JOURNALING_IOS_SIGNING_TEAM AND ERROR_JOURNALING_IOS_SIGNING_PROFILE)
        set_target_properties(${target} PROPERTIES
            XCODE_ATTRIBUTE_CODE_SIGNING_ALLOWED "YES"
            XCODE_ATTRIBUTE_CODE_SIGNING_REQUIRED "YES"
            XCODE_ATTRIBUTE_CODE_SIGN_STYLE "Manual"
            XCODE_ATTRIBUTE_CODE_SIGN_IDENTITY "${ERROR_JOURNALING_IOS_SIGNING_IDENTITY}"
            XCODE_ATTRIBUTE_DEVELOPMENT_TEAM "${ERROR_JOURNALING_IOS_SIGNING_TEAM}"
            XCODE_ATTRIBUTE_PROVISIONING_PROFILE_SPECIFIER "${ERROR_JOURNALING_IOS_SIGNING_PROFILE}")
    elseif(ERROR_JOURNALING_IOS_SIGNING_TEAM OR ERROR_JOURNALING_IOS_SIGNING_PROFILE)
        message(FATAL_ERROR "ERROR_JOURNALING_IOS_SIGNING_TEAM and ERROR_JOURNALING_IOS_SIGNING_PROFILE go together: one of "
            "them is set and the other is empty. Give both for a signed build, or neither for an unsigned one "
            "(docs/building.md, iOS).")
    endif()

    if(ERROR_JOURNALING_IOS_SIGNING_TEAM AND NOT ERROR_JOURNALING_IOS_WIDGET_SIGNING_PROFILE)
        message(WARNING "ERROR_JOURNALING_IOS_WIDGET_SIGNING_PROFILE is empty: this signed build has no Lock Screen widget "
            "(docs/releasing.md, iOS and TestFlight).")
    else()
        ej_add_ios_widget(${target} "${build_number}")
    endif()
endfunction()

# SPDX-License-Identifier: GPL-3.0-or-later
# Tracy's client for Field Test (docs/profiling.md). vcpkg's own port builds the client
# without on-demand profiling and offers no way to ask for a manual lifetime, and IclTracy.cmake's definitions reach
# only the code that uses the client, not the client itself, so the two halves could disagree. This overlay builds
# the client with the options the program needs and Tracy's CMake exports them, so every user of Tracy::TracyClient
# gets the same:
#   TRACY_ON_DEMAND        nothing is recorded until a profiler connects;
#   TRACY_MANUAL_LIFETIME  the profiler exists only between tracy::StartupProfiler() and tracy::ShutdownProfiler(),
#   TRACY_DELAYED_INIT     which the program calls from its switch (libs/profiling);
#   no TRACY_ONLY_LOCALHOST: the profiler on a computer reaches an iPhone over the local network;
#   TRACY_NO_CRASH_HANDLER: the system reports a crash (App Store Connect), not Tracy's signal handlers;
#   TRACY_NO_CODE_TRANSFER: without it, a connected profiler can read any file that the program can open and that is
#   older than the program.
# The source is Tracy's release, which can be newer than the one of vcpkg's baseline. fix-debug-install-dirs.patch is
# vcpkg's (baseline 9eec002d, port tracy 0.14.1#1);
# delayed-init-option.patch exports TRACY_DELAYED_INIT, which Tracy's CMake has no option for, and
# listen-again.patch adds tracy::ListenAgain(), which opens the port again after iOS suspended the program and took it.
# No tool is built.

# Static on Windows too, where the triplet asks for a DLL: the Windows package takes only Qt's DLLs with it, and a program
# without its TracyClient.dll does not start.
vcpkg_check_linkage(ONLY_STATIC_LIBRARY)

vcpkg_from_github(
    OUT_SOURCE_PATH SOURCE_PATH
    REPO wolfpld/tracy
    REF "v${VERSION}"
    SHA512 ec1991aa6689219e10f6390dddd648f62fcd5b55a28ee398fa0723af2af1169a01fd71fcd2e34f9d74e073c0b7cccc932509ac801062a10e287d0a248f7d71fd
    HEAD_REF master
    PATCHES
        fix-debug-install-dirs.patch
        delayed-init-option.patch
        listen-again.patch
)

# vcpkg's iOS triplet names no oldest system, so the client would be built for the newest one only. It is the one of the
# app: CMAKE_OSX_DEPLOYMENT_TARGET of the preset ios-base (CMakePresets.json).
if(VCPKG_TARGET_IS_IOS)
    set(VCPKG_OSX_DEPLOYMENT_TARGET "18.0")
endif()

vcpkg_cmake_configure(
    SOURCE_PATH ${SOURCE_PATH}
    OPTIONS
        -DTRACY_ENABLE=ON
        -DTRACY_ON_DEMAND=ON
        -DTRACY_MANUAL_LIFETIME=ON
        -DTRACY_DELAYED_INIT=ON
        -DTRACY_ONLY_LOCALHOST=OFF
        -DTRACY_NO_CRASH_HANDLER=ON
        -DTRACY_NO_CODE_TRANSFER=ON
        -DLEGACY=ON
        -DCMAKE_FIND_PACKAGE_TARGETS_GLOBAL=ON
        -DCMAKE_DISABLE_FIND_PACKAGE_Git=ON
    MAYBE_UNUSED_VARIABLES
        LEGACY
        CMAKE_DISABLE_FIND_PACKAGE_Git
)
vcpkg_cmake_install()
vcpkg_copy_pdbs()
vcpkg_cmake_config_fixup(PACKAGE_NAME Tracy CONFIG_PATH "lib/cmake/Tracy")
vcpkg_install_copyright(FILE_LIST "${SOURCE_PATH}/LICENSE")
file(REMOVE_RECURSE "${CURRENT_PACKAGES_DIR}/debug/include")

// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

namespace ej::bridge
{

/// Where this copy of the application came from. It decides whether the profiler starts by itself and whether About
/// lists the Developer page (docs/profiling.md).
enum class BuildChannel
{
    DEBUG,      ///< a developer's Debug build, on any system (main.cpp knows this, not the platform)
    TESTFLIGHT, ///< the iPhone or iPad build, installed from TestFlight
    APP_STORE,  ///< the same build, installed from the App Store
    RELEASE,    ///< any other release: a computer's, or an Android package
};

/// The channel of a build that is not a Debug one: ios/build_channel.mm, or RELEASE on every other system.
[[nodiscard]] BuildChannel build_channel();

} // namespace ej::bridge

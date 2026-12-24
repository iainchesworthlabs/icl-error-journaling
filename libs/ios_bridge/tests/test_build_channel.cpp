// SPDX-License-Identifier: GPL-3.0-or-later
#include "error_journaling/build_channel.hpp"

#include <catch2/catch_test_macros.hpp>

TEST_CASE("build_channel: a computer's build has no store and is a release", "[ios_bridge]")
{
    CHECK(ej::bridge::build_channel() == ej::bridge::BuildChannel::RELEASE);
}

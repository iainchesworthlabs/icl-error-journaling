// SPDX-License-Identifier: GPL-3.0-or-later
#include "desktop/session_end.hpp"

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>

#include <QTest>
#include <csignal>

using namespace ej::desktop;

TEST_CASE("A signal to end reaches the event loop", "[session-end]")
{
    const int signal = GENERATE(SIGTERM, SIGINT, SIGHUP);
    int ended = 0;
    const EndSignals end_signals([&] { ++ended; });

    REQUIRE(::raise(signal) == 0);
    CHECK(ended == 0);
    CHECK(QTest::qWaitFor([&] { return ended == 1; }));
}

TEST_CASE("The signals have their earlier effect again afterwards", "[session-end]")
{
    struct sigaction before{};
    REQUIRE(::sigaction(SIGTERM, nullptr, &before) == 0);
    {
        const EndSignals end_signals([] {});
        struct sigaction during{};
        REQUIRE(::sigaction(SIGTERM, nullptr, &during) == 0);
        CHECK(during.sa_handler != before.sa_handler);
    }
    struct sigaction after{};
    REQUIRE(::sigaction(SIGTERM, nullptr, &after) == 0);
    CHECK(after.sa_handler == before.sa_handler);
}

TEST_CASE("A signal that is ignored stays ignored", "[session-end]")
{
    REQUIRE(std::signal(SIGHUP, SIG_IGN) != SIG_ERR);
    {
        const EndSignals end_signals([] {});
        struct sigaction during{};
        REQUIRE(::sigaction(SIGHUP, nullptr, &during) == 0);
        CHECK(during.sa_handler == SIG_IGN);
    }
    std::signal(SIGHUP, SIG_DFL);
}

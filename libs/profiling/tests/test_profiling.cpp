// SPDX-License-Identifier: GPL-3.0-or-later
// ej::profiling before the profiler is started, which is every program's state until its switch says otherwise:
// the zones, frames, plots and messages run and record nothing, and nothing reports a connection. The tests do not
// call profiling::start(), which would open a port on the machine that runs them.
#include "error_journaling/profiling/control.hpp"
#include "error_journaling/profiling/zones.hpp"

#include <catch2/catch_test_macros.hpp>

#include <chrono>
#include <string>
#include <thread>

namespace
{

int counted_work(int count)
{
    EJ_PROFILE_ZONE("test: counted work");
    int total = 0;
    for (int i = 0; i < count; ++i)
    {
        total += i;
    }
    EJ_PROFILE_PLOT("test: total", static_cast<double>(total));
    return total;
}

} // namespace

TEST_CASE("the profiler is not running until it is started", "[profiling]")
{
    CHECK_FALSE(ej::profiling::started());
    CHECK_FALSE(ej::profiling::connected());
}

TEST_CASE("waiting for a profiler that was not started returns at once", "[profiling]")
{
    const auto began = std::chrono::steady_clock::now();
    CHECK_FALSE(ej::profiling::wait_for_connection(std::chrono::seconds{30}));
    CHECK(std::chrono::steady_clock::now() - began < std::chrono::seconds{1});
}

TEST_CASE("listening again starts nothing", "[profiling]")
{
    ej::profiling::listen_again();
    CHECK_FALSE(ej::profiling::started());
}

TEST_CASE("zones, frames, plots and messages are harmless while the profiler is not running", "[profiling]")
{
    int other_total = 0;
    std::thread other([&other_total] { other_total = counted_work(1000); });
    CHECK(counted_work(10) == 45);
    EJ_PROFILE_FRAME();
    EJ_PROFILE_MESSAGE("test: a message nobody records");
    const std::string text = "test: another";
    EJ_PROFILE_MESSAGE_TEXT(text.data(), text.size());
    EJ_PROFILE_THREAD("test");
    ej::profiling::ZoneSpan span;
    span.begin("test: span");
    span.end();
    span.end();
    other.join();
    CHECK(other_total == 499500);
    CHECK_FALSE(ej::profiling::started());
}

TEST_CASE("a build without Tracy has nothing to start", "[profiling]")
{
    if (ej::profiling::available())
    {
        SKIP("this build has Tracy, and starting it would open a port");
    }
    ej::profiling::start();
    CHECK_FALSE(ej::profiling::started());
    CHECK(ej::profiling::addresses().empty());
}

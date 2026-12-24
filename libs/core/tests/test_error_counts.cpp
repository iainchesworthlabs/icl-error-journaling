// SPDX-License-Identifier: GPL-3.0-or-later
#include "error_journaling/error_counts.hpp"
#include "golden_scenarios.hpp"

#include <catch2/catch_test_macros.hpp>

#include <chrono>
#include <string>
#include <utility>
#include <variant>

using namespace ej;
using namespace ej::test;

namespace
{

Entry named(std::uint64_t id, int hour, std::uint64_t type, std::string name)
{
    Entry entry = error_entry(id, on_day(hour, 0), type);
    std::get<ErrorEntry>(entry.m_Body).m_ErrorTypeLabel = std::move(name);
    return entry;
}

} // namespace

TEST_CASE("The ranges of days include today and cross a month", "[counts]")
{
    using namespace std::chrono_literals;
    const auto today = 2026y / 11 / 7;
    CHECK(first_day_of(CountRange::LAST_7_DAYS, today) == 2026y / 11 / 1);
    CHECK(first_day_of(CountRange::LAST_30_DAYS, today) == 2026y / 10 / 9);
    CHECK_FALSE(first_day_of(CountRange::ALL, today).has_value());
}

TEST_CASE("Errors are counted by type over several logs, the most frequent first", "[counts]")
{
    Log first = blank_scenario().m_Log;
    REQUIRE(first.add(named(1, 10, ERROR_WRONG_RESPONSE, "Wrong Response")).has_value());
    REQUIRE(first.add(named(2, 11, ERROR_SPEECH_DELAY, "Timed Out")).has_value());
    REQUIRE(first.add(named(3, 12, ERROR_SPEECH_DELAY, "Timed Out")).has_value());
    REQUIRE(first.add(free_note_entry(4, on_day(13, 0), "not an error")).has_value());
    REQUIRE(first.add(interaction_entry(5, on_day(13, 5), INTERACTION_START_TASK)).has_value());
    Log second = blank_scenario().m_Log;
    REQUIRE(second.add(named(6, 10, ERROR_SPEECH_DELAY, "Timed Out")).has_value());
    REQUIRE(second.add(named(7, 11, ERROR_STOPPED_RESPONDING, "Stopped Responding")).has_value());
    REQUIRE(second.add(named(8, 12, ERROR_WRONG_RESPONSE, "Wrong Response")).has_value());
    REQUIRE(second.set_deleted(test_id<EntryId>(8), true).has_value());

    ErrorCounts counts;
    CHECK(counts.total() == 0);
    CHECK(counts.sorted().empty());
    counts.add(first);
    counts.add(second);

    CHECK(counts.total() == 5);
    const auto sorted = counts.sorted();
    REQUIRE(sorted.size() == 3);
    CHECK(sorted[0].m_Type == test_id<ErrorTypeId>(ERROR_SPEECH_DELAY));
    CHECK(sorted[0].m_Count == 3);
    CHECK(sorted[1].m_Name == "Stopped Responding"); // one each: by name
    CHECK(sorted[2].m_Name == "Wrong Response");
}

TEST_CASE("A renamed type is one count under its latest name, whatever the order of the logs", "[counts]")
{
    Log older = blank_scenario().m_Log;
    REQUIRE(older.add(named(1, 10, ERROR_WRONG_RESPONSE, "Wrong Response")).has_value());
    Log newer = blank_scenario().m_Log;
    REQUIRE(newer.add(named(2, 11, ERROR_WRONG_RESPONSE, "Wrong Reply")).has_value());
    REQUIRE(newer.add(error_entry(3, on_day(12, 0), ERROR_WRONG_RESPONSE)).has_value()); // no name of its own

    for (const auto& order : {std::pair{&older, &newer}, std::pair{&newer, &older}})
    {
        ErrorCounts counts;
        counts.add(*order.first);
        counts.add(*order.second);
        const auto sorted = counts.sorted();
        REQUIRE(sorted.size() == 1);
        CHECK(sorted[0].m_Name == "Wrong Reply");
        CHECK(sorted[0].m_Count == 3);
    }
}

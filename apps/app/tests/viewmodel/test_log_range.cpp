// SPDX-License-Identifier: GPL-3.0-or-later
#include "support/range_rig.hpp"
#include "support/recording_repository.hpp"
#include "viewmodel/log_range.hpp"

#include <catch2/catch_test_macros.hpp>

#include <memory>
#include <optional>
#include <vector>

using namespace ej;
using namespace ej::test;
using namespace std::chrono_literals;
using viewmodel::date_range_text;
using viewmodel::full_date_text;
using viewmodel::LogRangeReader;

TEST_CASE("The words for a range of dates leave out what is the same", "[viewmodel][log_range][unit]")
{
    const std::chrono::year_month_day seventh = 2026y / 11 / 7;
    CHECK(full_date_text(seventh) == QStringLiteral("7 Nov 2026"));
    CHECK(full_date_text(2026y / 2 / 30).isEmpty());
    CHECK(date_range_text(seventh, seventh) == QStringLiteral("7 Nov 2026"));
    CHECK(date_range_text(2026y / 11 / 1, seventh) == QStringLiteral("1 to 7 Nov 2026"));
    CHECK(date_range_text(2026y / 10 / 9, seventh) == QStringLiteral("9 Oct to 7 Nov 2026"));
    CHECK(date_range_text(2025y / 11 / 7, seventh) == QStringLiteral("7 Nov 2025 to 7 Nov 2026"));
}

TEST_CASE("Today is the date where the device is", "[viewmodel][log_range][unit]")
{
    TestEnvironment world;
    world.m_Clock.set_wall(utc(2026, 11, 7, 14, 0)); // 01:00 on the 8th in Melbourne
    CHECK(viewmodel::local_today(world.environment()) == 2026y / 11 / 8);
}

TEST_CASE("The reader gives one log at a time and in order", "[viewmodel][log_range][unit]")
{
    RangeRig rig;
    const LogId first = rig.add(2026, 11, 5, {"Timed Out"});
    const LogId second = rig.add(2026, 11, 6, {"Timed Out"});
    LogRangeReader reader(rig.m_Gateway);
    std::vector<LogId> seen;
    std::optional<bool> finished;
    const auto arrived = [&](const StoredLog& log)
    {
        seen.push_back(log.m_Meta.m_Id);
        return true;
    };

    SECTION("all of them")
    {
        reader.read({second, first}, arrived, [&](bool ok) { finished = ok; });
        CHECK(rig.m_Gateway.pending() == 1); // the next is not asked for until this one has arrived
        rig.m_Gateway.run_all();
        CHECK(seen == std::vector<LogId>{second, first});
        CHECK(finished == true);
    }
    SECTION("none")
    {
        reader.read({}, arrived, [&](bool ok) { finished = ok; });
        CHECK(finished == true);
    }
    SECTION("a log that has been deleted is left out")
    {
        reader.read({first, second}, arrived, [&](bool ok) { finished = ok; });
        REQUIRE(rig.m_Storage.memory().hard_delete_log(first, HistoryDeleteConfirmation::confirmed(first)));
        rig.m_Gateway.run_all();
        CHECK(seen == std::vector<LogId>{second});
        CHECK(finished == true);
    }
    SECTION("a log that cannot be read ends it")
    {
        rig.m_Storage.repository().fail_next(RepositoryOp::LOAD_LOG);
        reader.read({first, second}, arrived, [&](bool ok) { finished = ok; });
        rig.m_Gateway.run_all();
        CHECK(seen.empty());
        CHECK(finished == false);
    }
    SECTION("cancelled")
    {
        reader.read({first, second}, arrived, [&](bool ok) { finished = ok; });
        reader.cancel();
        rig.m_Gateway.run_all();
        CHECK(seen.empty());
        CHECK_FALSE(finished.has_value());
    }
    SECTION("the reader has gone")
    {
        auto other = std::make_unique<LogRangeReader>(rig.m_Gateway);
        other->read({first}, arrived, [&](bool ok) { finished = ok; });
        other.reset();
        rig.m_Gateway.run_all();
        CHECK(seen.empty());
        CHECK_FALSE(finished.has_value());
    }
}

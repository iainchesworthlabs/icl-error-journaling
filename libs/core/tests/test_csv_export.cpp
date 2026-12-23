// SPDX-License-Identifier: GPL-3.0-or-later
#include "error_journaling/csv_export.hpp"
#include "error_journaling/header_history.hpp"
#include "fake_time_zone_provider.hpp"
#include "golden_scenarios.hpp"

#include <catch2/catch_test_macros.hpp>

#include <chrono>
#include <string>

using namespace ej;
using namespace ej::test;

namespace
{

std::string rows_of(const Scenario& scenario)
{
    const auto rows = render_csv_rows(scenario.m_Log, scenario.m_Context);
    REQUIRE(rows.has_value());
    return *rows;
}

} // namespace

TEST_CASE("A CSV cell is quoted when it must be, and is never a formula", "[csv]")
{
    CHECK(csv_cell("") == "");
    CHECK(csv_cell("Wrong Response") == "Wrong Response");
    CHECK(csv_cell("task 1, task 2") == "\"task 1, task 2\"");
    CHECK(csv_cell("said \"stop\"") == "\"said \"\"stop\"\"\"");
    CHECK(csv_cell("one\ntwo") == "\"one\ntwo\"");
    CHECK(csv_cell("=1+1") == "'=1+1");
    CHECK(csv_cell("+61") == "'+61");
    CHECK(csv_cell("-1") == "'-1");
    CHECK(csv_cell("@home") == "'@home");
    CHECK(csv_cell("=HYPERLINK(\"a\",\"b\")") == "\"'=HYPERLINK(\"\"a\"\",\"\"b\"\")\"");
}

TEST_CASE("The CSV starts with a byte-order mark and the column names", "[csv]")
{
    CHECK(csv_header() == "\xEF\xBB\xBF"
                          "Date,Time,UTC offset,Kind,Type,Text,Note,Unit,Environment,Location,Software version\r\n");
}

TEST_CASE("Each live entry is one row, with the header in force at its time", "[csv]")
{
    auto scenario = blank_scenario();
    Log& log = scenario.m_Log;
    REQUIRE(log.add(error_entry(1, on_day(10, 5, 9), ERROR_WRONG_RESPONSE, "task 1, step 2")).has_value());
    REQUIRE(change_header(log, HeaderField::UNIT_NUMBER, "31-prod", on_day(10, 10), test_id<EntryId>(2)).has_value());
    REQUIRE(log.add(interaction_entry(3, on_day(10, 15), INTERACTION_PAIRED_WITH, {PERSON_ALEX})).has_value());
    REQUIRE(log.add(free_note_entry(4, on_day(10, 20), "=all good")).has_value());
    REQUIRE(log.add(template_note_entry(5, on_day(9, 0, 0, 0, "Australia/Perth"), TEMPLATE_PLAYED, "1")).has_value());
    REQUIRE(log.add(error_entry(6, on_day(12, 30), ERROR_WRONG_RESPONSE)).has_value());
    REQUIRE(log.set_deleted(test_id<EntryId>(6), true).has_value());

    // The clock format of the log does not change the file.
    scenario.m_Context.m_TimeFormat = {.m_Style = TimeStyle::H12};
    scenario.m_Context.m_NameLevel = NameLevel::INITIALS;
    const std::string software = log.initial_header().m_SoftwareVersion->display();
    const std::string after = ",UNIT-31,prod,North Site," + software + "\r\n";
    CHECK(rows_of(scenario) ==
          "2026-11-07,10:05:09,UTC+11:00,Error,Wrong Response,Wrong Response,\"task 1, step 2\",UNIT-27,,North Site," +
              software + "\r\n" +
              "2026-11-07,10:10:00,UTC+11:00,Change,UNIT #,UNIT # changed: UNIT-27 \xE2\x86\x92 UNIT-31-prod," + after +
              "2026-11-07,10:15:00,UTC+11:00,Observation,Paired with,Paired with A.S.," + after +
              "2026-11-07,10:20:00,UTC+11:00,Note,,'=all good," + after +
              "2026-11-07,09:00:00,UTC+08:00,Note,Began task,Began task 1," + after);

    scenario.m_Context.m_NameLevel = NameLevel::HIDDEN;
    CHECK(rows_of(scenario).contains("Paired with someone"));
}

TEST_CASE("The type column has the name when the log has a phrase", "[csv][phrase]")
{
    auto scenario = blank_scenario();
    scenario.m_Context.m_ErrorPhrase = [](ErrorTypeId) { return std::optional<std::string>("{unit} was wrong"); };
    REQUIRE(scenario.m_Log.add(error_entry(1, on_day(10, 5), ERROR_WRONG_RESPONSE)).has_value());
    CHECK(rows_of(scenario).contains(",Error,Wrong Response,UNIT-27 was wrong,,"));
}

TEST_CASE("The UTC offset may be behind UTC and may have minutes", "[csv]")
{
    using namespace std::chrono_literals;
    const FakeTimeZoneProvider zones({{"West", -(3h + 30min)}, {"East", 9h + 30min}});
    auto scenario = blank_scenario();
    scenario.m_Context.m_Zones = &zones;
    REQUIRE(
        scenario.m_Log.add(error_entry(1, {utc(2026, 11, 7, 1, 0, 0, 500), "West"}, ERROR_WRONG_RESPONSE)).has_value());
    REQUIRE(scenario.m_Log.add(error_entry(2, {utc(2026, 11, 7, 20, 0), "East"}, ERROR_WRONG_RESPONSE)).has_value());
    const auto rows = rows_of(scenario);
    CHECK(rows.starts_with("2026-11-06,21:30:00,UTC-03:30,"));
    CHECK(rows.contains("\r\n2026-11-08,05:30:00,UTC+09:30,"));
}

TEST_CASE("Empty header fields are empty cells, and an empty log has no rows", "[csv]")
{
    auto scenario = blank_scenario();
    CHECK(rows_of(scenario).empty());

    HeaderValues header;
    header.m_LocalDate = scenario.m_Log.initial_header().m_LocalDate;
    scenario.m_Log = Log(header);
    REQUIRE(scenario.m_Log.add(error_entry(1, on_day(10, 5), ERROR_WRONG_RESPONSE)).has_value());
    CHECK(rows_of(scenario) == "2026-11-07,10:05:00,UTC+11:00,Error,Wrong Response,Wrong Response,,,,,\r\n");

    header.m_Location = LocationValue{.m_Id = std::nullopt, .m_Text = "Van, bay 2"};
    scenario.m_Log.set_initial_header(header);
    CHECK(rows_of(scenario).ends_with(",,,\"Van, bay 2\",\r\n"));
}

TEST_CASE("What the CSV cannot name is an error, not a gap", "[csv]")
{
    const auto error_of = [](const Scenario& scenario)
    {
        const auto rows = render_csv_rows(scenario.m_Log, scenario.m_Context);
        REQUIRE_FALSE(rows.has_value());
        return rows.error();
    };
    auto scenario = blank_scenario();
    REQUIRE(scenario.m_Log.add(error_entry(1, on_day(10, 5), ERROR_WRONG_RESPONSE)).has_value());

    auto no_location = scenario;
    no_location.m_Context.m_LocationName = nullptr;
    CHECK(error_of(no_location) == RenderError::UNKNOWN_LOCATION);
    auto no_type = scenario;
    no_type.m_Context.m_ErrorTypeName = nullptr;
    CHECK(error_of(no_type) == RenderError::UNKNOWN_ERROR_TYPE);
    auto no_zones = scenario;
    no_zones.m_Context.m_Zones = nullptr;
    CHECK(error_of(no_zones) == RenderError::UNKNOWN_ZONE);
}

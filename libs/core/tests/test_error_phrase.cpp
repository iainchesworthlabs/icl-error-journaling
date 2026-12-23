// SPDX-License-Identifier: GPL-3.0-or-later
#include "error_journaling/error_phrase.hpp"
#include "error_journaling/export_renderer.hpp"
#include "error_journaling/header_history.hpp"
#include "golden_scenarios.hpp"

#include <catch2/catch_test_macros.hpp>

#include <optional>
#include <string>

using namespace ej;
using namespace ej::test;

namespace
{

void set_phrase(Scenario& scenario, std::uint64_t type, std::string phrase)
{
    scenario.m_Context.m_ErrorPhrase = [id = test_id<ErrorTypeId>(type),
                                        phrase = std::move(phrase)](ErrorTypeId asked) -> std::optional<std::string>
    { return asked == id ? std::optional(phrase) : std::nullopt; };
}

std::string line_of(const Scenario& scenario, std::uint64_t entry)
{
    const auto line = render_entry_line(scenario.m_Log, test_id<EntryId>(entry), scenario.m_Context);
    REQUIRE(line.has_value());
    return *line;
}

} // namespace

TEST_CASE("A phrase may hold {unit} once and no other placeholder", "[phrase]")
{
    CHECK(validate_error_phrase("{unit} gave a wrong response").has_value());
    CHECK(validate_error_phrase("Gave a wrong response").has_value());
    CHECK(validate_error_phrase("{{unit}}").has_value());
    CHECK(validate_error_phrase("").error() == ErrorPhraseError::EMPTY);
    CHECK(validate_error_phrase("{unit").error() == ErrorPhraseError::UNBALANCED_BRACE);
    CHECK(validate_error_phrase("unit}").error() == ErrorPhraseError::UNBALANCED_BRACE);
    CHECK(validate_error_phrase("{person} stopped").error() == ErrorPhraseError::UNKNOWN_PLACEHOLDER);
    CHECK(validate_error_phrase("{unit} and {unit}").error() == ErrorPhraseError::REPEATED_PLACEHOLDER);

    CHECK(render_error_phrase("{unit} stopped {{early}}", "UNIT-27") == "UNIT-27 stopped {early}");
    CHECK(render_error_phrase("{person} stopped}", "UNIT-27") == "{person} stopped}");
}

TEST_CASE("An error line has the phrase in place of the name; the totals keep the name", "[export][phrase]")
{
    auto scenario = blank_scenario();
    scenario.m_Context.m_IncludeTotals = true;
    set_phrase(scenario, ERROR_WRONG_RESPONSE, "{unit} gave a wrong response");
    REQUIRE(scenario.m_Log.add(error_entry(1, on_day(10, 5), ERROR_WRONG_RESPONSE, "task 2")).has_value());
    REQUIRE(scenario.m_Log.add(error_entry(2, on_day(10, 6), ERROR_STOPPED_RESPONDING)).has_value());

    const auto text = render_export(scenario.m_Log, scenario.m_Context);
    REQUIRE(text.has_value());
    CHECK(text->ends_with("\n\n10:05 T| UNIT-27 gave a wrong response \xE2\x80\x93 task 2\n10:06 T| Stopped Responding"
                          "\n\nTotals: Wrong Response 1, Stopped Responding 1"));

    scenario.m_Context.m_ErrorPrefix = "";
    CHECK(line_of(scenario, 1) == "10:05 UNIT-27 gave a wrong response \xE2\x80\x93 task 2");
}

TEST_CASE("{unit} is the unit in force at the entry", "[export][phrase]")
{
    auto scenario = blank_scenario();
    set_phrase(scenario, ERROR_WRONG_RESPONSE, "{unit} gave a wrong response");
    REQUIRE(scenario.m_Log.add(error_entry(1, on_day(10, 5), ERROR_WRONG_RESPONSE)).has_value());
    REQUIRE(
        change_header(scenario.m_Log, HeaderField::UNIT_NUMBER, "31", on_day(10, 10), test_id<EntryId>(2)).has_value());
    REQUIRE(scenario.m_Log.add(error_entry(3, on_day(10, 15), ERROR_WRONG_RESPONSE)).has_value());
    CHECK(line_of(scenario, 1) == "10:05 T| UNIT-27 gave a wrong response");
    CHECK(line_of(scenario, 3) == "10:15 T| UNIT-31 gave a wrong response");

    // With no unit set, the prefix stands for the unit.
    HeaderValues no_unit = scenario.m_Log.initial_header();
    no_unit.m_UnitNumber.reset();
    scenario.m_Log = Log(no_unit);
    REQUIRE(scenario.m_Log.add(error_entry(1, on_day(10, 5), ERROR_WRONG_RESPONSE)).has_value());
    CHECK(line_of(scenario, 1) == "10:05 T| UNIT gave a wrong response");
}

TEST_CASE("A phrase stays on one line, and a blank one gives the name", "[export][phrase]")
{
    auto scenario = blank_scenario();
    REQUIRE(scenario.m_Log.add(error_entry(1, on_day(10, 5), ERROR_WRONG_RESPONSE)).has_value());
    set_phrase(scenario, ERROR_WRONG_RESPONSE, "gave a\nwrong  response ");
    CHECK(line_of(scenario, 1) == "10:05 T| gave a wrong response");
    set_phrase(scenario, ERROR_WRONG_RESPONSE, " \n ");
    CHECK(line_of(scenario, 1) == "10:05 T| Wrong Response");
}

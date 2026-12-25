// SPDX-License-Identifier: GPL-3.0-or-later
#include "error_journaling/configuration.hpp"

#include <catch2/catch_test_macros.hpp>

#include <algorithm>
#include <fstream>
#include <iterator>
#include <sstream>
#include <string>
#include <vector>

using ej::ConfigError;
using ej::Configuration;
using Code = ej::ConfigError::Code;

namespace
{

std::string read_file(const char* path)
{
    std::ifstream in(path, std::ios::binary);
    REQUIRE(in.good());
    return {std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>()};
}

std::string sample()
{
    return read_file(EJ_SAMPLE_CONFIG);
}

/// Replaces the first occurrence of `from`; the test fails if the sample does not contain it.
std::string edited(std::string text, const std::string& from, const std::string& to)
{
    const auto at = text.find(from);
    REQUIRE(at != std::string::npos);
    text.replace(at, from.size(), to);
    return text;
}

std::vector<ConfigError> errors_of(const std::string& json)
{
    const auto result = ej::import_configuration(json);
    REQUIRE_FALSE(result.has_value());
    return result.error();
}

bool has(const std::vector<ConfigError>& errors, Code code, const std::string& path)
{
    return std::any_of(errors.begin(), errors.end(),
                       [&](const ConfigError& e) { return e.m_Code == code && e.m_Path == path; });
}

Configuration imported(const std::string& json)
{
    auto result = ej::import_configuration(json);
    if (!result)
    {
        INFO(result.error().front().m_Message);
    }
    REQUIRE(result.has_value());
    return *result;
}

} // namespace

TEST_CASE("The sample configuration imports and exports byte for byte", "[config]")
{
    const auto text = sample();
    const auto configuration = imported(text);
    CHECK(configuration.m_Tester == "Sam Example");
    CHECK(configuration.m_UnitPrefix == "UNIT");
    CHECK(configuration.m_ErrorTypes.size() == 11);
    CHECK(configuration.m_Locations.size() == 2);
    CHECK(configuration.m_Templates.size() == 2);
    CHECK(configuration.m_ErrorTypes[0].m_Name == "Wrong Response");
    CHECK(ej::export_configuration(configuration) == text);
}

TEST_CASE("Import of an export equals the original, with unicode, retired types and all clock formats", "[config]")
{
    Configuration c;
    c.m_Tester = "Sam Éxample 日本 \"quoted\" \\ back\tslash";
    c.m_UnitPrefix = "UNIT";
    c.m_IncludeTotals = true;
    c.m_ErrorTypes.push_back({ej::ErrorTypeId{ej::Uuid::from_random(1, 1)}, "Wrong Response", false, 3});
    c.m_ErrorTypes.push_back({ej::ErrorTypeId{ej::Uuid::from_random(2, 2)}, "Old type", true, 3});
    c.m_ErrorTypes.push_back({ej::ErrorTypeId{ej::Uuid::from_random(3, 3)}, "Off the board", false, std::nullopt});
    c.m_Locations.push_back({ej::LocationId{ej::Uuid::from_random(4, 4)}, "North Site – ünïcode", 2, false});
    c.m_Locations.push_back({ej::LocationId{ej::Uuid::from_random(5, 5)}, "Gone", -1, true});
    c.m_Templates.push_back({ej::NoteTemplateId{ej::Uuid::from_random(6, 6)}, "Began task", "Which task?",
                             "Began task {value} {{twice}}", 1, ""});

    for (const bool twelve : {false, true})
    {
        for (const bool seconds : {false, true})
        {
            for (const bool lower : {false, true})
            {
                c.m_TimeFormat.m_Style = twelve ? ej::TimeStyle::H12 : ej::TimeStyle::H24;
                c.m_TimeFormat.m_Seconds = seconds;
                c.m_TimeFormat.m_Meridiem = lower ? ej::MeridiemCase::LOWER : ej::MeridiemCase::UPPER;
                const auto text = ej::export_configuration(c);
                const auto back = imported(text);
                CHECK(back.m_Tester == c.m_Tester);
                CHECK(back.m_TimeFormat == c.m_TimeFormat);
                CHECK(back.m_IncludeTotals == c.m_IncludeTotals);
                CHECK(back.m_ErrorTypes == c.m_ErrorTypes);
                CHECK(back.m_Locations == c.m_Locations);
                REQUIRE(back.m_Templates.size() == 1);
                CHECK(back.m_Templates[0].m_Id == c.m_Templates[0].m_Id);
                CHECK(back.m_Templates[0].m_OutputPattern == c.m_Templates[0].m_OutputPattern);
                CHECK(ej::export_configuration(back) == text);
            }
        }
    }
}

TEST_CASE("A retired type keeps its board position and does not clash with a live one", "[config]")
{
    // The second type is retired and shares position 3 with the first; the layout ignores it.
    Configuration c;
    c.m_Tester = "Sam Example";
    c.m_UnitPrefix = "UNIT";
    c.m_ErrorTypes.push_back({ej::ErrorTypeId{ej::Uuid::from_random(1, 1)}, "Wrong Response", false, 3});
    c.m_ErrorTypes.push_back({ej::ErrorTypeId{ej::Uuid::from_random(2, 2)}, "wrong response", true, 3});
    const auto back = imported(ej::export_configuration(c));
    CHECK(back.m_ErrorTypes[1].m_BoardPosition == 3);
    CHECK(back.m_ErrorTypes[1].m_Retired);
}

TEST_CASE("Export has a fixed layout", "[config]")
{
    const auto text = ej::export_configuration(Configuration{});
    CHECK(text.starts_with("{\n  \"schema_version\": 1,\n  \"preferences\": {\n"));
    CHECK(text.find('\r') == std::string::npos);
    CHECK(text.ends_with("  \"error_types\": [],\n  \"locations\": [],\n  \"note_templates\": []\n}\n"));
}

TEST_CASE("A byte-order mark is accepted", "[config]")
{
    CHECK(ej::import_configuration("\xEF\xBB\xBF" + sample()).has_value());
}

TEST_CASE("Files that are not configurations are rejected", "[config]")
{
    CHECK(errors_of("this is not json").front().m_Code == Code::MALFORMED_JSON);
    CHECK(errors_of("").front().m_Code == Code::MALFORMED_JSON);
    CHECK(errors_of("{\"schema_version\": 1,").front().m_Code == Code::MALFORMED_JSON);
    CHECK(errors_of("[1, 2]").front().m_Code == Code::WRONG_TYPE);
    CHECK(errors_of("42").front().m_Code == Code::MALFORMED_JSON);
}

TEST_CASE("The schema version is checked first", "[config]")
{
    CHECK(has(errors_of("{}"), Code::MISSING_FIELD, "/schema_version"));

    const auto future = errors_of(edited(sample(), "\"schema_version\": 1", "\"schema_version\": 2"));
    REQUIRE(future.size() == 1);
    CHECK(future[0].m_Code == Code::UNSUPPORTED_VERSION);
    CHECK(future[0].m_Path == "/schema_version");
    CHECK(future[0].m_Message.find("Update the app") != std::string::npos);

    CHECK(has(errors_of(edited(sample(), "\"schema_version\": 1", "\"schema_version\": 0")), Code::OUT_OF_RANGE,
              "/schema_version"));
    CHECK(has(errors_of(edited(sample(), "\"schema_version\": 1", "\"schema_version\": \"1\"")), Code::WRONG_TYPE,
              "/schema_version"));
    CHECK(has(errors_of(edited(sample(), "\"schema_version\": 1", "\"schema_version\": 1.5")), Code::WRONG_TYPE,
              "/schema_version"));
    CHECK(has(errors_of(edited(sample(), "\"schema_version\": 1", "\"schema_version\": 1e300")),
              Code::UNSUPPORTED_VERSION, "/schema_version"));
}

TEST_CASE("Duplicate ids and names are rejected", "[config]")
{
    SECTION("ids")
    {
        const auto id = std::string{"00000000-0000-4000-8000-0000000000a1"};
        const auto e = errors_of(edited(sample(), "00000000-0000-4000-8000-0000000000a2", id));
        CHECK(has(e, Code::DUPLICATE, "/error_types/1/id"));
    }
    SECTION("error type names, ignoring case")
    {
        const auto e = errors_of(edited(sample(), "\"Sequence Out of Order\"", "\"WRONG response\""));
        CHECK(has(e, Code::DUPLICATE, "/error_types/1/name"));
    }
    SECTION("location and template names")
    {
        CHECK(
            has(errors_of(edited(sample(), "\"South Site\"", "\"north site\"")), Code::DUPLICATE, "/locations/1/name"));
        CHECK(has(errors_of(edited(sample(), "\"Entered room\"", "\"Began task\"")), Code::DUPLICATE,
                  "/note_templates/1/name"));
    }
}

TEST_CASE("Board positions are 1 to 11 and unique among live types", "[config]")
{
    CHECK(has(errors_of(edited(sample(), "\"board_position\": 4", "\"board_position\": 3")), Code::DUPLICATE,
              "/error_types/3/board_position"));
    CHECK(has(errors_of(edited(sample(), "\"board_position\": 4", "\"board_position\": 0")), Code::OUT_OF_RANGE,
              "/error_types/3/board_position"));
    CHECK(has(errors_of(edited(sample(), "\"board_position\": 4", "\"board_position\": 12")), Code::OUT_OF_RANGE,
              "/error_types/3/board_position"));
    CHECK(has(errors_of(edited(sample(), "\"board_position\": 4", "\"board_position\": 4.5")), Code::WRONG_TYPE,
              "/error_types/3/board_position"));
    CHECK(has(errors_of(edited(sample(), "\"board_position\": 4", "\"board_position\": \"4\"")), Code::WRONG_TYPE,
              "/error_types/3/board_position"));
}

TEST_CASE("Ids must be UUIDs", "[config]")
{
    const auto old_id = std::string{"00000000-0000-4000-8000-0000000000b1"};
    CHECK(has(errors_of(edited(sample(), old_id, "not-a-uuid")), Code::BAD_ID, "/locations/0/id"));
    CHECK(has(errors_of(edited(sample(), old_id, "00000000-0000-0000-0000-000000000000")), Code::BAD_ID,
              "/locations/0/id"));
    CHECK(has(errors_of(edited(sample(), "\"id\": \"" + old_id + "\"", "\"id\": 7")), Code::WRONG_TYPE,
              "/locations/0/id"));
    CHECK(has(errors_of(edited(sample(), "\"id\": \"" + old_id + "\",", "")), Code::MISSING_FIELD, "/locations/0/id"));
}

TEST_CASE("Patterns, tester and prefix are validated", "[config]")
{
    CHECK(has(errors_of(edited(sample(), "Began task {value}", "Played")), Code::BAD_PATTERN,
              "/note_templates/0/output_pattern"));
    CHECK(has(errors_of(edited(sample(), "Began task {value}", "Played {value")), Code::BAD_PATTERN,
              "/note_templates/0/output_pattern"));
    CHECK(has(errors_of(edited(sample(), "Began task {value}", "Began task {name}")), Code::BAD_PATTERN,
              "/note_templates/0/output_pattern"));
    CHECK(has(errors_of(edited(sample(), "\"Sam Example\"", "\"\"")), Code::OUT_OF_RANGE, "/preferences/facilitator"));
    CHECK(
        has(errors_of(edited(sample(), "\"Sam Example\"", "\"   \"")), Code::OUT_OF_RANGE, "/preferences/facilitator"));
    CHECK(has(errors_of(edited(sample(), "\"UNIT\"", "\"UNIT-\"")), Code::OUT_OF_RANGE, "/preferences/unit_prefix"));
    CHECK(has(errors_of(edited(sample(), "\"UNIT\"", "\"UNIT #\"")), Code::OUT_OF_RANGE, "/preferences/unit_prefix"));
    CHECK(has(errors_of(edited(sample(), "\"UNIT\"", "\"\"")), Code::OUT_OF_RANGE, "/preferences/unit_prefix"));
    CHECK(has(errors_of(edited(sample(), "\"facilitator\": \"Sam Example\",", "")), Code::MISSING_FIELD,
              "/preferences/facilitator"));
}

TEST_CASE("Several faults are all reported, in file order", "[config]")
{
    auto text = edited(sample(), "\"Sam Example\"", "\"\"");
    text = edited(text, "\"Sequence Out of Order\"", "\"Wrong Response\"");
    text = edited(text, "00000000-0000-4000-8000-0000000000b2", "oops");
    text = edited(text, "Entered {value}", "Observer");

    const auto errors = errors_of(text);
    std::vector<std::string> paths;
    for (const auto& e : errors)
    {
        paths.push_back(e.m_Path);
        CHECK_FALSE(e.m_Message.empty());
        CHECK(e.m_Message.find(e.m_Path) != std::string::npos);
    }
    const std::vector<std::string> expected{"/preferences/facilitator", "/error_types/1/name", "/locations/1/id",
                                            "/note_templates/1/output_pattern"};
    CHECK(paths == expected);
}

TEST_CASE("Unknown keys are rejected", "[config]")
{
    CHECK(has(errors_of(edited(sample(), "\"schema_version\": 1,", "\"schema_version\": 1, \"extra\": 1,")),
              Code::UNKNOWN_FIELD, "/extra"));
    CHECK(has(errors_of(edited(sample(), "\"unit_prefix\"", "\"unitPrefix\": \"X\", \"unit_prefix\"")),
              Code::UNKNOWN_FIELD, "/preferences/unitPrefix"));
    CHECK(has(errors_of(edited(sample(), "\"retired\": false,\n      \"board_position\": 1",
                               "\"retired\": false, \"tileColour\": \"#fff\",\n      \"board_position\": 1")),
              Code::UNKNOWN_FIELD, "/error_types/0/tileColour"));
    CHECK(has(errors_of(edited(sample(), "\"seconds\": false", "\"seconds\": false, \"zone\": 1")), Code::UNKNOWN_FIELD,
              "/preferences/time_format/zone"));
    CHECK(has(errors_of(edited(sample(), "\"schema_version\": 1,", "\"schema_version\": 1, \"a/b~c\": 1,")),
              Code::UNKNOWN_FIELD, "/a~1b~0c"));
}

TEST_CASE("The clock format has defaults and rejects other values", "[config]")
{
    const auto without_meridiem = edited(sample(), ",\n      \"meridiem\": \"upper\"", "");
    CHECK(imported(without_meridiem).m_TimeFormat.m_Meridiem == ej::MeridiemCase::UPPER);

    const auto twelve_lower = edited(edited(sample(), "\"24h\"", "\"12h\""), "\"upper\"", "\"lower\"");
    const auto c = imported(twelve_lower);
    CHECK(c.m_TimeFormat.m_Style == ej::TimeStyle::H12);
    CHECK(c.m_TimeFormat.m_Meridiem == ej::MeridiemCase::LOWER);

    CHECK(has(errors_of(edited(sample(), "\"24h\"", "\"36h\"")), Code::OUT_OF_RANGE, "/preferences/time_format/style"));
    CHECK(has(errors_of(edited(sample(), "\"upper\"", "\"Title\"")), Code::OUT_OF_RANGE,
              "/preferences/time_format/meridiem"));
    CHECK(has(errors_of(edited(sample(), "\"seconds\": false", "\"seconds\": \"no\"")), Code::WRONG_TYPE,
              "/preferences/time_format/seconds"));
    CHECK(has(errors_of(edited(sample(), "\"include_totals\": false", "\"include_totals\": 0")), Code::WRONG_TYPE,
              "/preferences/include_totals"));
}

TEST_CASE("Wrong shapes are reported without stopping", "[config]")
{
    CHECK(has(errors_of(edited(sample(), "\"locations\": [", "\"locations\": {}, \"x\": [")), Code::WRONG_TYPE,
              "/locations"));
    CHECK(has(errors_of(edited(sample(), "\"preferences\": {", "\"preferences\": [], \"x\": {")), Code::WRONG_TYPE,
              "/preferences"));
    CHECK(has(errors_of("{\"schema_version\": 1}"), Code::MISSING_FIELD, "/preferences"));
    CHECK(has(errors_of("{\"schema_version\": 1}"), Code::MISSING_FIELD, "/note_templates"));
    CHECK(has(errors_of(edited(sample(), "\"locations\": [\n    {", "\"locations\": [\n    7, {")), Code::WRONG_TYPE,
              "/locations/0"));
}

TEST_CASE("Limits stop oversized files", "[config]")
{
    SECTION("over 1 MiB, before parsing")
    {
        std::string big = sample();
        big.append(ej::CONFIG_MAX_BYTES, ' ');
        const auto e = errors_of(big);
        REQUIRE(e.size() == 1);
        CHECK(e[0].m_Code == Code::OUT_OF_RANGE);
        CHECK(e[0].m_Path.empty());
    }
    SECTION("exactly 1 MiB is not too big")
    {
        std::string padded = sample();
        padded.append(ej::CONFIG_MAX_BYTES - padded.size(), ' ');
        CHECK(ej::import_configuration(padded).has_value());
    }
    SECTION("500 error types pass, 501 do not")
    {
        Configuration c;
        c.m_Tester = "Sam Example";
        c.m_UnitPrefix = "UNIT";
        for (std::uint64_t i = 1; i <= ej::CONFIG_MAX_ENTRIES_PER_LIST; ++i)
        {
            c.m_ErrorTypes.push_back(
                {ej::ErrorTypeId{ej::Uuid::from_random(i, i)}, "Type " + std::to_string(i), false, std::nullopt});
        }
        CHECK(ej::import_configuration(ej::export_configuration(c)).has_value());
        c.m_ErrorTypes.push_back(
            {ej::ErrorTypeId{ej::Uuid::from_random(999, 999)}, "One too many", false, std::nullopt});
        const auto e = errors_of(ej::export_configuration(c));
        REQUIRE(e.size() == 1);
        CHECK(e[0].m_Code == Code::OUT_OF_RANGE);
        CHECK(e[0].m_Path == "/error_types");
    }
}

TEST_CASE("Messages never echo a long value", "[config]")
{
    const std::string long_value(120, 'z');
    const auto errors = errors_of(edited(sample(), "\"24h\"", "\"" + long_value + "\""));
    REQUIRE_FALSE(errors.empty());
    for (const auto& e : errors)
    {
        CHECK(e.m_Message.find(long_value) == std::string::npos);
    }
    CHECK(has(errors, Code::OUT_OF_RANGE, "/preferences/time_format/style"));
}

TEST_CASE("A template may name its icon; a file without the key is read as before", "[config]")
{
    const auto configuration = imported(sample());
    CHECK(configuration.m_Templates[0].m_Icon == "list");
    CHECK(configuration.m_Templates[1].m_Icon == "speech");

    // The key is optional: a template without it has the default icon, and the export leaves the key out.
    auto without = configuration;
    without.m_Templates[0].m_Icon.clear();
    const std::string text = ej::export_configuration(without);
    CHECK(text.find("\"icon\": \"list\"") == std::string::npos);
    CHECK(text.find("\"icon\": \"speech\"") != std::string::npos);
    const auto again = imported(text);
    CHECK(again.m_Templates[0].m_Icon.empty());
    CHECK(again.m_Templates[1].m_Icon == "speech");
}

TEST_CASE("An icon name is lower-case letters, digits and dashes, and no longer than 32", "[config]")
{
    const std::string base = sample();
    const std::string icon = "\"icon\": \"list\"";

    CHECK(imported(edited(base, icon, "\"icon\": \"file-2\"")).m_Templates[0].m_Icon == "file-2");
    CHECK(imported(edited(base, icon, "\"icon\": \"" + std::string(32, 'a') + "\"")).m_Templates[0].m_Icon.size() ==
          32);

    CHECK(has(errors_of(edited(base, icon, "\"icon\": \"List\"")), Code::OUT_OF_RANGE, "/note_templates/0/icon"));
    CHECK(has(errors_of(edited(base, icon, "\"icon\": \"a b\"")), Code::OUT_OF_RANGE, "/note_templates/0/icon"));
    CHECK(has(errors_of(edited(base, icon, "\"icon\": \"\"")), Code::OUT_OF_RANGE, "/note_templates/0/icon"));
    CHECK(has(errors_of(edited(base, icon, "\"icon\": \"" + std::string(33, 'a') + "\"")), Code::OUT_OF_RANGE,
              "/note_templates/0/icon"));
    CHECK(has(errors_of(edited(base, icon, "\"icon\": 5")), Code::WRONG_TYPE, "/note_templates/0/icon"));
}

TEST_CASE("An error says what it is about as data, as well as in words", "[config]")
{
    using Problem = ConfigError::Problem;
    const std::string base = sample();

    SECTION("a blank name")
    {
        const auto errors = errors_of(edited(base, "\"name\": \"Stopped Responding\"", "\"name\": \" \""));
        REQUIRE(errors.size() == 1);
        CHECK(errors[0].m_Problem == Problem::EMPTY);
        CHECK(errors[0].m_Section == "error_types");
        CHECK(errors[0].m_Item == 8);
        CHECK(errors[0].m_Field == "name");
    }
    SECTION("a missing key")
    {
        const auto errors = errors_of(edited(base, "      \"value_prompt\": \"Which task?\",\n", ""));
        REQUIRE(errors.size() == 1);
        CHECK(errors[0].m_Code == Code::MISSING_FIELD);
        CHECK(errors[0].m_Problem == Problem::EMPTY);
        CHECK(errors[0].m_Section == "note_templates");
        CHECK(errors[0].m_Item == 1);
        CHECK(errors[0].m_Field == "value_prompt");
    }
    SECTION("a name that is too long")
    {
        const auto errors =
            errors_of(edited(base, "\"name\": \"Stopped Responding\"", "\"name\": \"" + std::string(201, 'x') + "\""));
        REQUIRE(errors.size() == 1);
        CHECK(errors[0].m_Problem == Problem::TOO_LONG);
        CHECK(errors[0].m_Limit == 200);
    }
    SECTION("a name in use")
    {
        const auto errors = errors_of(edited(base, "\"name\": \"South Site\"", "\"name\": \"North Site\""));
        REQUIRE(errors.size() == 1);
        CHECK(errors[0].m_Problem == Problem::NAME_TAKEN);
        CHECK(errors[0].m_Section == "locations");
        CHECK(errors[0].m_Item == 2);
        CHECK(errors[0].m_Other == 1);
        CHECK(errors[0].m_Value == "North Site");
    }
    SECTION("a board position in use")
    {
        const auto errors = errors_of(edited(base, "\"board_position\": 2", "\"board_position\": 1"));
        REQUIRE(errors.size() == 1);
        CHECK(errors[0].m_Problem == Problem::POSITION_TAKEN);
        CHECK(errors[0].m_Item == 2);
        CHECK(errors[0].m_Other == 1);
        CHECK(errors[0].m_Value == "1");
    }
    SECTION("the three faults of a pattern")
    {
        CHECK(errors_of(edited(base, "Began task {value}", "Played"))[0].m_Problem == Problem::NO_PLACEHOLDER);
        CHECK(errors_of(edited(base, "Began task {value}", "Played {value"))[0].m_Problem == Problem::STRAY_BRACE);
        CHECK(errors_of(edited(base, "Began task {value}", "Began task {name}"))[0].m_Problem ==
              Problem::UNKNOWN_PLACEHOLDER);
    }
    SECTION("a preference and the whole file")
    {
        const auto preference = errors_of(edited(base, "\"style\": \"24h\"", "\"style\": \"13h\""));
        REQUIRE(preference.size() == 1);
        CHECK(preference[0].m_Section == "preferences");
        CHECK(preference[0].m_Item == 0);
        CHECK(preference[0].m_Field == "time_format/style");

        const auto file = errors_of("[1]");
        REQUIRE(file.size() == 1);
        CHECK(file[0].m_Section.empty());
        CHECK(file[0].m_Field.empty());
        CHECK(file[0].m_Item == 0);
    }
    SECTION("a key with a slash in it")
    {
        const auto errors =
            errors_of(edited(base, "\"include_totals\": false", "\"a/b~c\": 1, \"include_totals\": false"));
        REQUIRE(errors.size() == 1);
        CHECK(errors[0].m_Code == Code::UNKNOWN_FIELD);
        CHECK(errors[0].m_Field == "a/b~c");
    }
}

// ---------------------------------------------------------------------------------------------------------------- unit
// environments (PRF-11): the optional `unit_environments` key of the preferences.

namespace
{

const std::string PREFIX_LINE = "\"unit_prefix\": \"UNIT\",";

/// The sample with a `unit_environments` value written after the prefix, as the export writes it.
std::string with_environments(const std::string& value)
{
    return edited(sample(), PREFIX_LINE, PREFIX_LINE + "\n    \"unit_environments\": " + value + ",");
}

} // namespace

TEST_CASE("Without the unit_environments key the defaults stay and the file round-trips byte for byte",
          "[config][environment]")
{
    const auto text = sample();
    REQUIRE(text.find("unit_environments") == std::string::npos);
    const auto configuration = imported(text);
    CHECK(configuration.m_UnitEnvironments == std::vector<std::string>{"prod", "dev"});
    CHECK(configuration.m_UnitEnvironments == ej::default_unit_environments());
    CHECK(ej::export_configuration(configuration) == text);
    // A configuration made in code has the defaults too.
    CHECK(Configuration{}.m_UnitEnvironments == ej::default_unit_environments());
}

TEST_CASE("A file may replace the list of environments; the export writes the key only then", "[config][environment]")
{
    const auto text = with_environments("[\n      \"staging\",\n      \"prod\",\n      \"pre-prod\"\n    ]");
    const auto configuration = imported(text);
    CHECK(configuration.m_UnitEnvironments == std::vector<std::string>{"staging", "prod", "pre-prod"});
    // The order of the file is the order of the picker, and the file comes back as it went in.
    CHECK(ej::export_configuration(configuration) == text);

    // One value is enough.
    const auto one = imported(with_environments("[\n      \"live\"\n    ]"));
    CHECK(one.m_UnitEnvironments == std::vector<std::string>{"live"});
    CHECK(ej::export_configuration(one).find("\"unit_environments\": [\n      \"live\"\n    ],") != std::string::npos);

    // The same list as the default is not written, so the export of such a file is the file without the key.
    const auto same = imported(with_environments("[\"prod\", \"dev\"]"));
    CHECK(same.m_UnitEnvironments == ej::default_unit_environments());
    CHECK(ej::export_configuration(same) == sample());
    // The same names in another order are a different list.
    const auto reversed = imported(with_environments("[\"dev\", \"prod\"]"));
    CHECK(reversed.m_UnitEnvironments == std::vector<std::string>{"dev", "prod"});
    CHECK(ej::export_configuration(reversed).find("\"unit_environments\"") != std::string::npos);

    // A null value is the same as no key.
    CHECK(imported(with_environments("null")).m_UnitEnvironments == ej::default_unit_environments());
}

TEST_CASE("The list of environments survives an export and an import", "[config][environment]")
{
    Configuration configuration = imported(sample());
    configuration.m_UnitEnvironments = {"qa", "uat", "prod-eu"};
    const auto text = ej::export_configuration(configuration);
    CHECK(imported(text).m_UnitEnvironments == configuration.m_UnitEnvironments);
    CHECK(ej::export_configuration(imported(text)) == text);
}

TEST_CASE("The list of environments needs at least one name, written as lower-case letters, digits and dashes",
          "[config][environment]")
{
    const std::string path = "/preferences/unit_environments";

    // Empty list.
    {
        const auto errors = errors_of(with_environments("[]"));
        REQUIRE(errors.size() == 1);
        CHECK(errors[0].m_Code == Code::OUT_OF_RANGE);
        CHECK(errors[0].m_Path == path);
        CHECK(errors[0].m_Problem == ConfigError::Problem::EMPTY);
        CHECK(errors[0].m_Section == "preferences");
        CHECK(errors[0].m_Field == "unit_environments");
        CHECK(errors[0].m_Item == 0);
        CHECK(errors[0].m_Message.find("at least one environment") != std::string::npos);
    }
    // Not a list, or not text.
    CHECK(has(errors_of(with_environments("\"prod\"")), Code::WRONG_TYPE, path));
    CHECK(has(errors_of(with_environments("{}")), Code::WRONG_TYPE, path));
    CHECK(has(errors_of(with_environments("[\"prod\", 5]")), Code::WRONG_TYPE, path + "/1"));
    CHECK(has(errors_of(with_environments("[null]")), Code::WRONG_TYPE, path + "/0"));
    // Names.
    for (const char* bad :
         {"\"Prod\"", "\"pre prod\"", "\"pre_prod\"", "\"-prod\"", "\"prod-\"", "\"-\"", "\"pr\\u00f6d\""})
    {
        INFO(bad);
        const auto errors = errors_of(with_environments(std::string("[\"dev\", ") + bad + "]"));
        REQUIRE(errors.size() == 1);
        CHECK(errors[0].m_Code == Code::OUT_OF_RANGE);
        CHECK(errors[0].m_Path == path + "/1");
        CHECK(errors[0].m_Item == 2);
        CHECK(errors[0].m_Field == "unit_environments");
        CHECK(errors[0].m_Problem == ConfigError::Problem::OTHER);
    }
    {
        const auto errors = errors_of(with_environments("[\"prod\", \"\"]"));
        REQUIRE(errors.size() == 1);
        CHECK(errors[0].m_Path == path + "/1");
        CHECK(errors[0].m_Problem == ConfigError::Problem::EMPTY);
    }
    {
        const auto longest = imported(with_environments("[\"" + std::string(20, 'a') + "\"]"));
        CHECK(longest.m_UnitEnvironments.front().size() == 20);
        const auto errors = errors_of(with_environments("[\"" + std::string(21, 'a') + "\"]"));
        REQUIRE(errors.size() == 1);
        CHECK(errors[0].m_Problem == ConfigError::Problem::TOO_LONG);
        CHECK(errors[0].m_Limit == 20);
        CHECK(errors[0].m_Item == 1);
    }
}

TEST_CASE("An environment may be listed once only", "[config][environment]")
{
    const auto errors = errors_of(with_environments("[\"prod\", \"dev\", \"prod\"]"));
    REQUIRE(errors.size() == 1);
    CHECK(errors[0].m_Code == Code::DUPLICATE);
    CHECK(errors[0].m_Path == "/preferences/unit_environments/2");
    CHECK(errors[0].m_Problem == ConfigError::Problem::NAME_TAKEN);
    CHECK(errors[0].m_Item == 3);
    CHECK(errors[0].m_Other == 1);
    CHECK(errors[0].m_Value == "prod");
    CHECK(errors[0].m_Field == "unit_environments");
}

TEST_CASE("Every problem of the environments is reported, and the rest of the file is still read",
          "[config][environment]")
{
    const auto errors = errors_of(
        edited(with_environments("[\"Prod\", \"dev\", \"dev\"]"), "\"name\": \"Wrong Response\"", "\"name\": \"\""));
    CHECK(has(errors, Code::OUT_OF_RANGE, "/preferences/unit_environments/0"));
    CHECK(has(errors, Code::DUPLICATE, "/preferences/unit_environments/2"));
    CHECK(has(errors, Code::OUT_OF_RANGE, "/error_types/0/name"));
    // An unknown key next to it is still refused.
    CHECK(has(errors_of(edited(sample(), PREFIX_LINE, PREFIX_LINE + "\n    \"unit_environment\": [\"prod\"],")),
              Code::UNKNOWN_FIELD, "/preferences/unit_environment"));
}

// ----------------------------------------------------------------------------------------------------------------
// error prefix (PRF-13): the optional `error_prefix` key of the preferences.

namespace
{

/// The sample with an `error_prefix` value written after the unit prefix, as the export writes it.
std::string with_error_prefix(const std::string& value)
{
    return edited(sample(), PREFIX_LINE, PREFIX_LINE + "\n    \"error_prefix\": " + value + ",");
}

} // namespace

TEST_CASE("Without the error_prefix key the default T| stays and the file round-trips byte for byte",
          "[config][error_prefix]")
{
    const auto text = sample();
    REQUIRE(text.find("error_prefix") == std::string::npos);
    const auto configuration = imported(text);
    CHECK(configuration.m_ErrorPrefix == "T|");
    CHECK(ej::export_configuration(configuration) == text);
    CHECK(Configuration{}.m_ErrorPrefix == "T|");
}

TEST_CASE("A file may set the error prefix, also to nothing; the export writes the key only when it differs",
          "[config][error_prefix]")
{
    const auto custom = imported(with_error_prefix("\"ERR:\""));
    CHECK(custom.m_ErrorPrefix == "ERR:");
    const auto text = ej::export_configuration(custom);
    CHECK(text.find("\"error_prefix\": \"ERR:\"") != std::string::npos);
    CHECK(imported(text).m_ErrorPrefix == "ERR:");

    const auto empty = imported(with_error_prefix("\"\""));
    CHECK(empty.m_ErrorPrefix.empty());
    const auto empty_text = ej::export_configuration(empty);
    CHECK(empty_text.find("\"error_prefix\": \"\"") != std::string::npos);
    CHECK(imported(empty_text).m_ErrorPrefix.empty());

    // Spaces at either end are dropped; an explicit T| is the default and is not written back.
    CHECK(imported(with_error_prefix("\"  >>  \"")).m_ErrorPrefix == ">>");
    CHECK(ej::export_configuration(imported(with_error_prefix("\"T|\""))).find("error_prefix") == std::string::npos);
}

TEST_CASE("The error prefix is refused when it is too long, has a line break or a tab, or is not text",
          "[config][error_prefix]")
{
    // 12 characters are allowed, 13 are not; characters are counted, not bytes.
    CHECK(imported(with_error_prefix("\"123456789012\"")).m_ErrorPrefix == "123456789012");
    const auto too_long = errors_of(with_error_prefix("\"1234567890123\""));
    CHECK(has(too_long, Code::OUT_OF_RANGE, "/preferences/error_prefix"));
    CHECK(too_long.front().m_Problem == ConfigError::Problem::TOO_LONG);
    CHECK(too_long.front().m_Limit == 12);
    CHECK(
        imported(
            with_error_prefix(
                "\"\xC3\xA9\xC3\xA9\xC3\xA9\xC3\xA9\xC3\xA9\xC3\xA9\xC3\xA9\xC3\xA9\xC3\xA9\xC3\xA9\xC3\xA9\xC3\xA9\""))
            .m_ErrorPrefix.size() == 24);

    CHECK(has(errors_of(with_error_prefix("\"a\\nb\"")), Code::OUT_OF_RANGE, "/preferences/error_prefix"));
    CHECK(has(errors_of(with_error_prefix("\"a\\tb\"")), Code::OUT_OF_RANGE, "/preferences/error_prefix"));
    CHECK(has(errors_of(with_error_prefix("\"a\\u2028b\"")), Code::OUT_OF_RANGE, "/preferences/error_prefix"));
    CHECK(has(errors_of(with_error_prefix("5")), Code::WRONG_TYPE, "/preferences/error_prefix"));
}

TEST_CASE("The error prefix helpers trim spaces and judge the text", "[config][error_prefix]")
{
    CHECK(ej::trim_error_prefix("  T|  ") == "T|");
    CHECK(ej::trim_error_prefix("   ").empty());
    CHECK(ej::trim_error_prefix("a b") == "a b");
    CHECK(ej::error_prefix_problem("") == ej::ErrorPrefixProblem::NONE);
    CHECK(ej::error_prefix_problem("T|") == ej::ErrorPrefixProblem::NONE);
    CHECK(ej::error_prefix_problem("1234567890123") == ej::ErrorPrefixProblem::TOO_LONG);
    CHECK(ej::error_prefix_problem("a\tb") == ej::ErrorPrefixProblem::CONTROL_CHARACTER);
    CHECK(ej::error_prefix_problem("a\nb") == ej::ErrorPrefixProblem::CONTROL_CHARACTER);
    CHECK(ej::error_prefix_problem("a\xC2\x85"
                                   "b") == ej::ErrorPrefixProblem::CONTROL_CHARACTER);
}

TEST_CASE("config.observation_types: read, write and refuse", "[config][interaction]")
{
    const auto config = imported(sample());
    REQUIRE(config.m_InteractionTypes.size() == 6);
    CHECK(config.m_InteractionTypes[0].m_Name == "Paired with");
    CHECK(config.m_InteractionTypes[0].m_BoardPosition == 1);
    CHECK(config.m_InteractionTypes[0].m_LinePattern == "Paired with {person}");
    CHECK(config.m_InteractionTypes[0].m_Asks == ej::InteractionAsks::PERSON);
    CHECK(config.m_InteractionTypes[1].m_Asks == ej::InteractionAsks::TEXT);
    CHECK_FALSE(config.m_InteractionTypes[2].m_LinePattern.has_value());
    CHECK(config.m_InteractionTypes[2].m_Asks == ej::InteractionAsks::NOTHING);
    CHECK(config.m_InteractionTypes[3].m_LinePattern == "Assigned {person} {value}");

    SECTION("a written file reads back the same")
    {
        const auto written = ej::export_configuration(config);
        CHECK(written == sample());
        const auto again = imported(written);
        REQUIRE(again.m_InteractionTypes.size() == 6);
        for (std::size_t i = 0; i < 4; ++i)
        {
            CHECK(again.m_InteractionTypes[i].m_Id == config.m_InteractionTypes[i].m_Id);
            CHECK(again.m_InteractionTypes[i].m_LinePattern == config.m_InteractionTypes[i].m_LinePattern);
        }
    }
    SECTION("absent keys give an empty list and the file still reads")
    {
        auto text = sample();
        text.erase(text.find(",\n  \"observation_types\""));
        text += "\n}\n";
        const auto old_shape = imported(text);
        CHECK(old_shape.m_InteractionTypes.empty());
        CHECK_FALSE(old_shape.m_InteractionsBoardEnabled.has_value());
        const auto written = ej::export_configuration(old_shape);
        CHECK(written.find("observation_types") == std::string::npos);
        CHECK(written.find("observations_board_enabled") == std::string::npos);
    }
    SECTION("an empty list is accepted")
    {
        auto text = sample();
        text.erase(text.find("\"observation_types\""));
        text += "\"observation_types\": []\n}\n";
        CHECK(imported(text).m_InteractionTypes.empty());
    }
    SECTION("a duplicate name is refused, ignoring case")
    {
        const auto errors = errors_of(edited(sample(), "\"Assigned\"", "\"paired WITH\""));
        REQUIRE(errors.size() == 1);
        CHECK(errors[0].m_Code == Code::DUPLICATE);
        CHECK(errors[0].m_Path == "/observation_types/3/name");
        CHECK(errors[0].m_Problem == ConfigError::Problem::NAME_TAKEN);
        CHECK(errors[0].m_Section == "observation_types");
        CHECK(errors[0].m_Item == 4);
        CHECK(errors[0].m_Other == 1);
    }
    SECTION("positions are 1 to 11 and used once")
    {
        const std::string from = "\"board_position\": 4,\n      \"line_pattern\": \"Assigned";
        const auto position = [&](const std::string& value)
        {
            return errors_of(
                edited(sample(), from, "\"board_position\": " + value + ",\n      \"line_pattern\": \"Assigned"));
        };
        const auto taken = position("3");
        REQUIRE(taken.size() == 1);
        CHECK(taken[0].m_Problem == ConfigError::Problem::POSITION_TAKEN);
        CHECK(has(taken, Code::DUPLICATE, "/observation_types/3/board_position"));
        CHECK(has(position("0"), Code::OUT_OF_RANGE, "/observation_types/3/board_position"));
        CHECK(has(position("12"), Code::OUT_OF_RANGE, "/observation_types/3/board_position"));
        CHECK(has(position("\"4\""), Code::WRONG_TYPE, "/observation_types/3/board_position"));
    }
    SECTION("a retired type may share a position with a live one")
    {
        const auto text = edited(sample(), "\"retired\": false,\n      \"board_position\": 4,",
                                 "\"retired\": true,\n      \"board_position\": 3,");
        CHECK(imported(text).m_InteractionTypes.size() == 6);
    }
    SECTION("a bad line is refused")
    {
        using Problem = ConfigError::Problem;
        const std::string from = "\"Paired with {person}\"";
        const auto problem_of = [&](const std::string& pattern)
        {
            const auto errors = errors_of(edited(sample(), from, pattern));
            REQUIRE(errors.size() == 1);
            CHECK(errors[0].m_Path == "/observation_types/0/line_pattern");
            return errors[0].m_Problem;
        };
        CHECK(problem_of("\"Paired with {person\"") == Problem::STRAY_BRACE);
        CHECK(problem_of("\"Paired with {name}\"") == Problem::UNKNOWN_PLACEHOLDER);
        CHECK(problem_of("\"{person} and {person}\"") == Problem::REPEATED_PLACEHOLDER);
        CHECK(problem_of("\"{value} {value}\"") == Problem::REPEATED_PLACEHOLDER);
        CHECK(problem_of("\"  \"") == Problem::EMPTY);
    }
    SECTION("an unknown key and a list that is not a list are refused")
    {
        CHECK(has(errors_of(edited(sample(), "\"line_pattern\": \"Paired with {person}\"",
                                   "\"line_pattern\": \"Paired with {person}\", \"asks\": \"person\"")),
                  Code::UNKNOWN_FIELD, "/observation_types/0/asks"));
        CHECK(has(errors_of(edited(sample(), "\"observation_types\": [", "\"observation_types\": {}, \"x\": [")),
                  Code::WRONG_TYPE, "/observation_types"));
    }
}

TEST_CASE("config.no_people: a setup file never holds a person", "[config][interaction]")
{
    for (const char* key : {"people", "residents"})
    {
        INFO(key);
        const auto errors =
            errors_of(edited(sample(), "\"schema_version\": 1,",
                             std::string("\"schema_version\": 1, \"") + key + "\": [\"Alex Sample\"],"));
        REQUIRE(errors.size() == 1);
        CHECK(errors[0].m_Code == Code::UNKNOWN_FIELD);
        CHECK(errors[0].m_Problem == ConfigError::Problem::PEOPLE_IN_FILE);
        CHECK(errors[0].m_Path == std::string("/") + key);
        CHECK(errors[0].m_Message.find("never holds people") != std::string::npos);
        // The message names the key, not the names in it.
        CHECK(errors[0].m_Message.find("Alex Sample") == std::string::npos);
    }
    // Inside an interaction type too.
    CHECK(has(errors_of(edited(sample(), "0000000000d3\",", "0000000000d3\", \"people\": [],")), Code::UNKNOWN_FIELD,
              "/observation_types/2/people"));
    // Nothing the writer produces holds a person key.
    const auto written = ej::export_configuration(imported(sample()));
    CHECK(written.find("\"people\"") == std::string::npos);
    CHECK(written.find("\"residents\"") == std::string::npos);
}

TEST_CASE("config.sample_still_valid: the sample reads and keeps its old parts", "[config][interaction]")
{
    const auto config = imported(sample());
    CHECK(config.m_ErrorTypes.size() == 11);
    CHECK(config.m_Locations.size() == 2);
    CHECK(config.m_Templates.size() == 2);
    CHECK(config.m_InteractionTypes.size() == 6);
    CHECK(config.m_Tester == "Sam Example");
    CHECK_FALSE(config.m_InteractionsBoardEnabled.has_value());
}

TEST_CASE("config.board_switch: the file can carry the switch, and without it nothing changes", "[config][interaction]")
{
    const auto without = imported(sample());
    CHECK_FALSE(without.m_InteractionsBoardEnabled.has_value());

    const std::string anchor = "\"include_totals\": false";
    const auto on = imported(edited(sample(), anchor, anchor + ", \"observations_board_enabled\": true"));
    REQUIRE(on.m_InteractionsBoardEnabled.has_value());
    CHECK(*on.m_InteractionsBoardEnabled);
    const auto off = imported(edited(sample(), anchor, anchor + ", \"observations_board_enabled\": false"));
    REQUIRE(off.m_InteractionsBoardEnabled.has_value());
    CHECK_FALSE(*off.m_InteractionsBoardEnabled);

    SECTION("both values survive a write and a read")
    {
        CHECK(ej::export_configuration(on).find("\"observations_board_enabled\": true") != std::string::npos);
        CHECK(imported(ej::export_configuration(on)).m_InteractionsBoardEnabled == true);
        CHECK(imported(ej::export_configuration(off)).m_InteractionsBoardEnabled == false);
        CHECK(ej::export_configuration(on) == ej::export_configuration(imported(ej::export_configuration(on))));
    }
    SECTION("a value that is not true or false is refused")
    {
        CHECK(has(errors_of(edited(sample(), anchor, anchor + ", \"observations_board_enabled\": \"yes\"")),
                  Code::WRONG_TYPE, "/preferences/observations_board_enabled"));
    }
}

// ---------------------------------------------------------------------------------------------------------------------
// The rename of Interactions to Observations: setup files written before it keep reading (`legacy` spellings)
// ---------------------------------------------------------------------------------------------------------------------

namespace
{

/// A setup file as the build before the rename wrote it (`interaction_types`, `interactions_board_enabled`). Written by
/// that build from the stand-in data, never by hand.
std::string legacy_fixture(const char* name)
{
    return read_file((std::string(EJ_FIXTURE_DIR) + "/legacy-interactions/" + name).c_str());
}

} // namespace

TEST_CASE("config.read_old_keys: a file with the old keys reads to the same setup as one with the new keys",
          "[config][interaction][legacy]")
{
    const auto old_file = imported(legacy_fixture("setup-interaction-keys.json"));
    const auto current = imported(sample());
    REQUIRE(old_file.m_InteractionTypes.size() == 6);
    REQUIRE(current.m_InteractionTypes.size() == 6);
    CHECK(ej::export_configuration(old_file) == ej::export_configuration(current));

    const auto board_on = imported(legacy_fixture("setup-interaction-keys-board-on.json"));
    REQUIRE(board_on.m_InteractionsBoardEnabled.has_value());
    CHECK(*board_on.m_InteractionsBoardEnabled);
    CHECK(board_on.m_InteractionTypes.size() == 6);
}

TEST_CASE("config.write_new_keys: a setup written from an old file has only the new keys, and reads back equal",
          "[config][interaction][legacy]")
{
    const auto board_on = imported(legacy_fixture("setup-interaction-keys-board-on.json"));
    const auto written = ej::export_configuration(board_on);
    CHECK(written.find("interaction_types") == std::string::npos);
    CHECK(written.find("interactions_board_enabled") == std::string::npos);
    CHECK(written.find("\"observation_types\"") != std::string::npos);
    CHECK(written.find("\"observations_board_enabled\": true") != std::string::npos);
    CHECK(ej::export_configuration(imported(written)) == written);
    // The sample the app ships is the new form, and the old file's setup writes to exactly it (without the switch).
    CHECK(ej::export_configuration(imported(legacy_fixture("setup-interaction-keys.json"))) == sample());
}

TEST_CASE("config.both_spellings_refused: a file with both spellings of one key is refused and names both",
          "[config][interaction][legacy]")
{
    const std::string old_list = legacy_fixture("setup-interaction-keys.json");
    const auto with_both =
        edited(sample(), "\"observation_types\": [", "\"interaction_types\": [], \"observation_types\": [");
    const auto errors = errors_of(with_both);
    REQUIRE(errors.size() == 1);
    CHECK(errors[0].m_Code == Code::DUPLICATE);
    CHECK(errors[0].m_Path == "/interaction_types");
    CHECK(errors[0].m_Message.find("observation_types") != std::string::npos);
    CHECK(errors[0].m_Message.find("interaction_types") != std::string::npos);
    CHECK_FALSE(old_list.empty());

    const std::string anchor = "\"include_totals\": false";
    const auto board = errors_of(edited(
        sample(), anchor, anchor + ", \"observations_board_enabled\": true, \"interactions_board_enabled\": false"));
    REQUIRE(board.size() == 1);
    CHECK(board[0].m_Path == "/preferences/interactions_board_enabled");
    CHECK(board[0].m_Message.find("observations_board_enabled") != std::string::npos);
}

TEST_CASE("config.error_sections: a problem names the section the file used, old or new",
          "[config][interaction][legacy]")
{
    const std::string old_text = legacy_fixture("setup-interaction-keys.json");
    const auto old_errors = errors_of(edited(old_text, "\"board_position\": 1,", "\"board_position\": 12,"));
    REQUIRE(old_errors.size() == 1);
    CHECK(old_errors[0].m_Path == "/interaction_types/0/board_position");
    CHECK(old_errors[0].m_Section == "interaction_types");
    CHECK(old_errors[0].m_Item == 1);

    const auto new_errors = errors_of(edited(sample(), "\"board_position\": 1,", "\"board_position\": 12,"));
    REQUIRE(new_errors.size() == 1);
    CHECK(new_errors[0].m_Path == "/observation_types/0/board_position");
    CHECK(new_errors[0].m_Section == "observation_types");

    const auto board_type = errors_of(
        edited(old_text, "\"line_pattern\": \"Paired with {person}\"", "\"line_pattern\": \"Paired with {nobody}\""));
    REQUIRE(board_type.size() == 1);
    CHECK(board_type[0].m_Section == "interaction_types");
    CHECK(board_type[0].m_Code == Code::BAD_PATTERN);
}

TEST_CASE("config.export_phrase: an error type may have a phrase, read, written and refused", "[config][phrase]")
{
    using Problem = ConfigError::Problem;
    const std::string position = "\"board_position\": 1";
    const auto with_phrase = [&](const std::string& phrase)
    { return edited(sample(), position, position + ",\n      \"export_phrase\": " + phrase); };

    CHECK_FALSE(imported(sample()).m_ErrorTypes[0].m_ExportPhrase.has_value());

    const auto text = with_phrase("\"{unit} gave a wrong response\"");
    const auto config = imported(text);
    CHECK(config.m_ErrorTypes[0].m_ExportPhrase == "{unit} gave a wrong response");
    CHECK_FALSE(config.m_ErrorTypes[1].m_ExportPhrase.has_value());
    CHECK(ej::export_configuration(config) == text);

    const auto problem_of = [&](const std::string& phrase)
    {
        const auto errors = errors_of(with_phrase(phrase));
        REQUIRE(errors.size() == 1);
        CHECK(errors[0].m_Path == "/error_types/0/export_phrase");
        return errors[0].m_Problem;
    };
    CHECK(problem_of("\"{unit gave\"") == Problem::STRAY_BRACE);
    CHECK(problem_of("\"{person} gave\"") == Problem::UNKNOWN_PLACEHOLDER);
    CHECK(problem_of("\"{unit} {unit}\"") == Problem::REPEATED_PLACEHOLDER);
    CHECK(problem_of("\"  \"") == Problem::EMPTY);
    CHECK(problem_of("\"" + std::string(501, 'x') + "\"") == Problem::TOO_LONG);
    CHECK(problem_of("7") == Problem::OTHER);
}

TEST_CASE("config.location_board: a location may have a board, read, written and refused", "[config][location_board]")
{
    const std::string wrong_response = "00000000-0000-4000-8000-0000000000a1";
    const std::string incorrect_action = "00000000-0000-4000-8000-0000000000a3";
    const std::string order = "\"sort_order\": 1,\n      \"retired\": false\n    },\n    {\n      \"id\": "
                              "\"00000000-0000-4000-8000-0000000000b2\"";
    const auto with_board = [&](const std::string& board)
    {
        std::string changed = order;
        changed.insert(changed.find("false") + 5, ",\n      \"board\": " + board);
        return edited(sample(), order, changed);
    };

    CHECK_FALSE(imported(sample()).m_Locations[0].m_Board.has_value());

    // A short list leaves the last tiles empty.
    const auto config = imported(with_board("[null, \"" + incorrect_action + "\", \"" + wrong_response + "\"]"));
    REQUIRE(config.m_Locations[0].m_Board.has_value());
    const auto& board = *config.m_Locations[0].m_Board;
    CHECK_FALSE(board[0].has_value());
    CHECK(board[1] == config.m_ErrorTypes[2].m_Id);
    CHECK(board[2] == config.m_ErrorTypes[0].m_Id);
    CHECK_FALSE(board[10].has_value());
    CHECK_FALSE(config.m_Locations[1].m_Board.has_value());

    // What the app writes, it reads as the same.
    const auto written = ej::export_configuration(config);
    CHECK(imported(written).m_Locations == config.m_Locations);
    CHECK(ej::export_configuration(imported(written)) == written);

    // A board with no types is a board of its own.
    CHECK(imported(with_board("[]")).m_Locations[0].m_Board == ej::LocationBoard{});

    const auto refused = [&](const std::string& text, const std::string& path)
    {
        const auto errors = errors_of(with_board(text));
        REQUIRE(errors.size() == 1);
        CHECK(errors[0].m_Path == path);
        return errors[0].m_Code;
    };
    CHECK(refused("7", "/locations/0/board") == Code::WRONG_TYPE);
    CHECK(refused("[null,null,null,null,null,null,null,null,null,null,null,null]", "/locations/0/board") ==
          Code::OUT_OF_RANGE);
    CHECK(refused("[7]", "/locations/0/board/0") == Code::WRONG_TYPE);
    CHECK(refused("[\"nonsense\"]", "/locations/0/board/0") == Code::BAD_ID);
    CHECK(refused("[null, \"00000000-0000-4000-8000-0000000000ff\"]", "/locations/0/board/1") == Code::BAD_ID);
    CHECK(refused("[\"" + wrong_response + "\", \"" + wrong_response + "\"]", "/locations/0/board/1") ==
          Code::DUPLICATE);
}

TEST_CASE("config.details: an error type may ask for details, read, written and refused", "[config][details]")
{
    using Problem = ConfigError::Problem;
    const std::string position = "\"board_position\": 1";
    const auto with_details = [&](const std::string& details)
    { return edited(sample(), position, position + ",\n      \"details\": " + details); };

    CHECK(imported(sample()).m_ErrorTypes[0].m_Details.empty());

    const auto text = with_details("[\"Expected\", \"Actual\"]");
    const auto config = imported(text);
    CHECK(config.m_ErrorTypes[0].m_Details == std::vector<std::string>{"Expected", "Actual"});
    CHECK(config.m_ErrorTypes[1].m_Details.empty());
    CHECK(ej::export_configuration(config) == text);

    // No names is the same as no key, and the key is not written.
    CHECK(ej::export_configuration(imported(with_details("[]"))) == sample());

    const auto error_of = [&](const std::string& details)
    {
        const auto errors = errors_of(with_details(details));
        REQUIRE(errors.size() == 1);
        return errors[0];
    };
    CHECK(error_of("\"Expected\"").m_Code == Code::WRONG_TYPE);
    CHECK(error_of("[\"A\", \"B\", \"C\"]").m_Code == Code::OUT_OF_RANGE);
    CHECK(error_of("[\"A\", 7]").m_Path == "/error_types/0/details/1");
    CHECK(error_of("[\"A\", \"A\"]").m_Code == Code::DUPLICATE);
    CHECK(error_of("[\" \"]").m_Problem == Problem::EMPTY);
    CHECK(error_of("[\"" + std::string(41, 'x') + "\"]").m_Problem == Problem::TOO_LONG);
    CHECK(error_of("[\"A\\nB\"]").m_Code == Code::OUT_OF_RANGE);
}

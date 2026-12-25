// SPDX-License-Identifier: GPL-3.0-or-later
#include "error_journaling/csv_export.hpp"
#include "error_journaling/error_details.hpp"
#include "error_journaling/export_renderer.hpp"
#include "error_journaling/journal_record.hpp"
#include "error_journaling/stored_log.hpp"
#include "golden_scenarios.hpp"
#include "storage_samples.hpp"

#include <catch2/catch_test_macros.hpp>

#include <string>
#include <utility>

using namespace ej;
using namespace ej::test;

namespace
{

const ErrorDetails TWO = {{"Expected", "task 2"}, {"Actual", "task 3"}};

Entry with_details(Entry entry, ErrorDetails details)
{
    std::get<ErrorEntry>(entry.m_Body).m_Details = std::move(details);
    return entry;
}

JournalRecord record_of(Entry entry)
{
    JournalBody body = AddEntryBody{std::move(entry)};
    const auto version = journal_version_for(body);
    return JournalRecord{version, 2, sample_id<LogId>(100), std::move(body)};
}

/// The line with `from` replaced and a checksum that is right again.
std::string changed(std::string line, const std::string& from, const std::string& to)
{
    constexpr std::size_t CRC_SUFFIX_BYTES = 18;
    line = line.substr(0, line.size() - CRC_SUFFIX_BYTES) + "}";
    const auto at = line.find(from);
    REQUIRE(at != std::string::npos);
    line.replace(at, from.size(), to);
    static constexpr std::string_view HEX = "0123456789abcdef";
    std::string digits;
    for (int shift = 28; shift >= 0; shift -= 4)
    {
        digits.push_back(HEX[(crc32(line) >> static_cast<unsigned>(shift)) & 0x0FU]);
    }
    return line.substr(0, line.size() - 1) + ",\"crc\":\"" + digits + "\"}";
}

} // namespace

TEST_CASE("details.validate: a name and a value each, on one line, at most two", "[details]")
{
    using Problem = ErrorDetailsProblem;
    CHECK(validate_error_details({}).has_value());
    CHECK(validate_error_details(TWO).has_value());
    CHECK(validate_error_details({{"A", "1"}, {"B", "2"}, {"C", "3"}}).error() == Problem::TOO_MANY);
    CHECK(validate_error_details({{"A", "1"}, {"A", "2"}}).error() == Problem::REPEATED_NAME);
    CHECK(validate_error_details({{"", "1"}}).error() == Problem::EMPTY);
    CHECK(validate_error_details({{"A", " "}}).error() == Problem::EMPTY);
    CHECK(validate_error_details({{"A\tB", "1"}}).error() == Problem::CONTROL_CHARACTER);
    CHECK(validate_error_details({{"A", "1\n2"}}).error() == Problem::CONTROL_CHARACTER);
    CHECK(validate_error_details({{"A", "\xFF"}}).error() == Problem::CONTROL_CHARACTER);
    CHECK(validate_detail_name(std::string(MAX_DETAIL_NAME_CODE_POINTS, 'x')).has_value());
    CHECK(validate_detail_name(std::string(MAX_DETAIL_NAME_CODE_POINTS + 1, 'x')).error() == Problem::TOO_LONG);
    CHECK(validate_error_details({{"A", std::string(MAX_DETAIL_VALUE_CODE_POINTS + 1, 'x')}}).error() ==
          Problem::TOO_LONG);
}

TEST_CASE("details.stored: the text reads back, and nothing else is accepted", "[details]")
{
    CHECK(stored_error_details(TWO) == "Expected\ttask 2\nActual\ttask 3");
    CHECK(parse_error_details(stored_error_details(TWO)).value() == TWO);
    for (const char* bad : {"", "Expected", "Expected\t", "\ttask 2", "Expected\ttask 2\n", "\nExpected\ttask 2",
                            "Expected\ttask\t2", "A\t1\nA\t2", "A\t1\nB\t2\nC\t3"})
    {
        INFO(bad);
        CHECK_FALSE(parse_error_details(bad).has_value());
    }
}

TEST_CASE("details.journal: an error with details is version 4, and one without is as before", "[details][journal]")
{
    const auto plain = encode_record(record_of(sample_error(1, 5)));
    REQUIRE(plain.has_value());
    CHECK(plain->starts_with("{\"v\":1,"));
    CHECK(plain->find("details") == std::string::npos);

    const auto line = encode_record(record_of(with_details(sample_error(1, 5), TWO)));
    REQUIRE(line.has_value());
    CHECK(line->starts_with("{\"v\":4,"));
    CHECK(line->find(R"("details":"Expected\ttask 2\nActual\ttask 3")") != std::string::npos);

    const auto decoded = decode_record(*line);
    REQUIRE(decoded.has_value());
    CHECK(decoded->m_Version == JOURNAL_VERSION_DETAILS);
    const auto& body = std::get<AddEntryBody>(decoded->m_Body);
    CHECK(std::get<ErrorEntry>(body.m_Entry.m_Body).m_Details == TWO);
    CHECK(encode_record(*decoded).value() == *line);

    // An edit has the version of what it writes: 4 with details, 1 once they are cleared.
    CHECK(journal_version_for(EditEntryBody{with_details(sample_error(1, 5), TWO), sample_time(6)}) ==
          JOURNAL_VERSION_DETAILS);
    CHECK(journal_version_for(EditEntryBody{sample_error(1, 5), sample_time(6)}) == JOURNAL_VERSION);
}

TEST_CASE("details.journal_damage: a record with damaged or misplaced details is refused", "[details][journal]")
{
    const auto line = encode_record(record_of(with_details(sample_error(1, 5), TWO)));
    REQUIRE(line.has_value());
    for (std::size_t i = 0; i < line->size(); ++i)
    {
        std::string flipped = *line;
        flipped[i] = static_cast<char>(flipped[i] ^ 0x01);
        INFO("byte " << i);
        CHECK_FALSE(decode_record(flipped).has_value());
    }
    for (std::size_t size = 0; size < line->size(); ++size)
    {
        CHECK_FALSE(decode_record(std::string_view(*line).substr(0, size)).has_value());
    }

    // With a checksum that is right.
    CHECK(decode_record(changed(*line, "task 2", "task 4")).has_value());
    CHECK(decode_record(changed(*line, "\"v\":4", "\"v\":1")).error() == DecodeError::MALFORMED);
    CHECK(decode_record(changed(*line, R"(Expected\t)", "Expected")).error() == DecodeError::BAD_FIELD);
    CHECK(decode_record(changed(*line, "Actual", "Expected")).error() == DecodeError::BAD_FIELD);
    CHECK(
        decode_record(changed(*line, R"("details":"Expected\ttask 2\nActual\ttask 3")", R"("details":null)")).error() ==
        DecodeError::MALFORMED);
    const auto plain = encode_record(record_of(sample_error(1, 5)));
    CHECK(decode_record(changed(*plain, "\"v\":1", "\"v\":4")).error() == DecodeError::MALFORMED);
}

TEST_CASE("details.entry: an entry with details that are not valid is refused", "[details]")
{
    CHECK(validate_entry(with_details(sample_error(1, 5), TWO)).has_value());
    const auto refused = validate_entry(with_details(sample_error(1, 5), {{"Expected", ""}}));
    REQUIRE_FALSE(refused.has_value());
    CHECK(refused.error().m_Kind == StorageErrorKind::INVALID_ARGUMENT);
}

TEST_CASE("details.export: the line and the CSV text have the details between brackets", "[details][export][csv]")
{
    auto scenario = blank_scenario();
    scenario.m_Context.m_IncludeTotals = true;
    REQUIRE(scenario.m_Log.add(with_details(error_entry(1, on_day(10, 5), ERROR_WRONG_RESPONSE, "asked twice"), TWO))
                .has_value());
    REQUIRE(scenario.m_Log.add(with_details(error_entry(2, on_day(10, 6), ERROR_WRONG_RESPONSE), {{"Actual", "none"}}))
                .has_value());
    const auto text = render_export(scenario.m_Log, scenario.m_Context);
    REQUIRE(text.has_value());
    CHECK(text->ends_with("\n\n10:05 T| Wrong Response (Expected: task 2, Actual: task 3) \xE2\x80\x93 asked twice"
                          "\n10:06 T| Wrong Response (Actual: none)\n\nTotals: Wrong Response 2"));

    scenario.m_Context.m_ErrorPhrase = [](ErrorTypeId) -> std::optional<std::string>
    { return "{unit} gave a wrong response"; };
    const auto line = render_entry_line(scenario.m_Log, test_id<EntryId>(2), scenario.m_Context);
    REQUIRE(line.has_value());
    CHECK(*line == "10:06 T| UNIT-27 gave a wrong response (Actual: none)");
}

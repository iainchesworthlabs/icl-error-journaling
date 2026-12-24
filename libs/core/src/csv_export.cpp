// SPDX-License-Identifier: GPL-3.0-or-later
#include "error_journaling/csv_export.hpp"

#include "error_journaling/header_history.hpp"
#include "error_journaling/iso_date.hpp"

#include <chrono>
#include <cstdlib>
#include <iterator>
#include <span>
#include <string>
#include <variant>

namespace ej
{

namespace
{

constexpr std::string_view BYTE_ORDER_MARK = "\xEF\xBB\xBF";
constexpr std::string_view LINE_END = "\r\n";
constexpr std::string_view COLUMNS[] = {
    "Date",        "Time",     "UTC offset",      "Kind", "Type", "Text", "Note", "Unit",
    "Environment", "Location", "Software version"};

std::string_view kind_of(const Entry& entry)
{
    if (std::holds_alternative<ErrorEntry>(entry.m_Body))
    {
        return "Error";
    }
    if (std::holds_alternative<InteractionEntry>(entry.m_Body))
    {
        return "Observation";
    }
    return std::holds_alternative<NoteEntry>(entry.m_Body) ? "Note" : "Change";
}

/// "UTC+11:00". The letters keep a spreadsheet from reading it as a time or a formula.
std::string utc_offset(const LocalTime& local, UtcMillis utc)
{
    using namespace std::chrono;
    const auto local_seconds = sys_days{local.m_Date}.time_since_epoch() + local.m_SinceMidnight;
    const auto offset = round<minutes>(local_seconds - floor<seconds>(utc.time_since_epoch())).count();
    const auto two_digits = [](auto number) { return (number < 10 ? "0" : "") + std::to_string(number); };
    return std::string(offset < 0 ? "UTC-" : "UTC+") + two_digits(std::abs(offset) / 60) + ":" +
           two_digits(std::abs(offset) % 60);
}

template <std::size_t N>
std::string row_of(const std::string (&cells)[N])
{
    static_assert(N == std::size(COLUMNS));
    std::string row;
    for (const std::string& cell : cells)
    {
        if (&cell != &cells[0])
        {
            row += ',';
        }
        row += csv_cell(cell);
    }
    row += LINE_END;
    return row;
}

Result<std::string, RenderError> location_text(const HeaderValues& header, const ExportContext& context)
{
    if (!header.m_Location)
    {
        return std::string{};
    }
    if (!header.m_Location->m_Id)
    {
        return header.m_Location->m_Text;
    }
    const auto name = context.m_LocationName ? context.m_LocationName(*header.m_Location->m_Id) : std::string_view{};
    if (name.empty())
    {
        return fail(RenderError::UNKNOWN_LOCATION);
    }
    return std::string(name);
}

} // namespace

std::string csv_cell(std::string_view value)
{
    std::string cell;
    if (!value.empty() && std::string_view("=+-@\t\r").contains(value.front()))
    {
        cell += '\'';
    }
    cell += value;
    if (cell.find_first_of(",\"\r\n") == std::string::npos)
    {
        return cell;
    }
    std::string quoted = "\"";
    for (const char c : cell)
    {
        if (c == '"')
        {
            quoted += '"';
        }
        quoted += c;
    }
    quoted += '"';
    return quoted;
}

std::string csv_header()
{
    std::string out(BYTE_ORDER_MARK);
    for (const std::string_view column : COLUMNS)
    {
        if (column != COLUMNS[0])
        {
            out += ',';
        }
        out += column;
    }
    out += LINE_END;
    return out;
}

Result<std::string, RenderError> render_csv_rows(const Log& log, const ExportContext& context)
{
    const HeaderHistory history(log);
    constexpr TimeFormat with_seconds{.m_Style = TimeStyle::H24, .m_Seconds = true};
    std::string out;
    for (const Entry* entry : log.sorted_entries(false))
    {
        const auto local =
            context.m_Zones != nullptr
                ? context.m_Zones->to_local(entry->m_Captured)
                : Result<LocalTime, TimeZoneProvider::Error>(fail(TimeZoneProvider::Error::UNKNOWN_ZONE));
        if (!local)
        {
            return fail(RenderError::UNKNOWN_ZONE);
        }
        const auto words = render_entry_words(*entry, history, context);
        if (!words)
        {
            return fail(words.error());
        }
        const HeaderValues header = history.at(entry->m_Captured.m_Utc);
        const auto location = location_text(header, context);
        if (!location)
        {
            return fail(location.error());
        }
        const auto& unit = header.m_UnitNumber;
        out += row_of({format_iso_date(local->m_Date).value_or(std::string{}), format_time(*local, with_seconds),
                       utc_offset(*local, entry->m_Captured.m_Utc), std::string(kind_of(*entry)), words->m_Type,
                       words->m_Text, words->m_Note,
                       unit ? std::string(context.m_UnitPrefix) + "-" + std::string(unit->digits()) : std::string{},
                       unit ? std::string(unit->environment()) : std::string{}, *location,
                       header.m_SoftwareVersion ? header.m_SoftwareVersion->display() : std::string{}});
    }
    return out;
}

} // namespace ej

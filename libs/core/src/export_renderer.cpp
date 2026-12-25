// SPDX-License-Identifier: GPL-3.0-or-later
#include "error_journaling/export_renderer.hpp"

#include "error_journaling/error_phrase.hpp"
#include "error_journaling/export_format.hpp"
#include "error_journaling/extra_versions.hpp"
#include "error_journaling/header_history.hpp"
#include "error_journaling/profiling/zones.hpp"
#include "error_journaling/unit_number.hpp"

#include <algorithm>

namespace ej
{

namespace
{

/// The byte length of the white space character at `i`, or 0 if it is not one. White space is every ASCII control
/// character and the space, plus NEL, the no-break space and the two Unicode line and paragraph separators.
std::size_t white_space_length(std::string_view text, std::size_t i)
{
    const auto byte = [&](std::size_t k) { return k < text.size() ? static_cast<unsigned char>(text[k]) : 0U; };
    const unsigned c = byte(i);
    if (c <= 0x20 || c == 0x7F)
    {
        return 1;
    }
    if (c == 0xC2 && (byte(i + 1) == 0x85 || byte(i + 1) == 0xA0))
    {
        return 2;
    }
    if (c == 0xE2 && byte(i + 1) == 0x80 && (byte(i + 2) == 0xA8 || byte(i + 2) == 0xA9))
    {
        return 3;
    }
    return 0;
}

/// Rule 9: runs of white space, line breaks included, become one space, and the ends are trimmed, so a value is always
/// one line with no trailing white space.
std::string collapse(std::string_view text)
{
    std::string out;
    bool pending_space = false;
    for (std::size_t i = 0; i < text.size();)
    {
        if (const auto length = white_space_length(text, i); length != 0)
        {
            pending_space = !out.empty();
            i += length;
            continue;
        }
        if (pending_space)
        {
            out += ' ';
            pending_space = false;
        }
        out += text[i++];
    }
    return out;
}

std::string format_date(std::chrono::year_month_day date)
{
    const auto month = static_cast<unsigned>(date.month());
    std::string out = std::to_string(static_cast<unsigned>(date.day()));
    out += ' ';
    out += month >= 1 && month <= 12 ? export_format::MONTH_NAMES[month - 1] : std::string_view("???");
    out += ' ';
    out += std::to_string(static_cast<int>(date.year()));
    return out;
}

void append_labelled(std::string& out, std::string_view label, std::string_view value)
{
    out += label;
    out += export_format::LABEL_COLON;
    if (!value.empty())
    {
        out += ' ';
        out += value;
    }
}

Result<std::string, RenderError> location_name(const ExportContext& context, LocationId id)
{
    const auto name = context.m_LocationName ? context.m_LocationName(id) : std::string_view{};
    if (name.empty())
    {
        return fail(RenderError::UNKNOWN_LOCATION);
    }
    return collapse(name);
}

Result<std::string, RenderError> error_type_name(const ExportContext& context, ErrorTypeId id)
{
    const auto name = context.m_ErrorTypeName ? context.m_ErrorTypeName(id) : std::string_view{};
    if (name.empty())
    {
        return fail(RenderError::UNKNOWN_ERROR_TYPE);
    }
    return collapse(name);
}

/// The name an error entry prints: the snapshot taken at the tap when it has one (a later rename does not touch it),
/// otherwise the name looked up by id (data written before snapshots).
Result<std::string, RenderError> entry_type_name(const ExportContext& context, const ErrorEntry& entry)
{
    if (!entry.m_ErrorTypeLabel.empty())
    {
        return collapse(entry.m_ErrorTypeLabel);
    }
    return error_type_name(context, entry.m_ErrorType);
}

/// What an error line says after its prefix: the current phrase of the type, or `name` when it has no phrase. {unit}
/// is the unit in force at the entry, or the unit prefix alone while no unit is set.
std::string error_text(const ExportContext& context, const HeaderHistory& history, const Entry& entry,
                       const ErrorEntry& error, const std::string& name)
{
    if (const auto phrase = context.m_ErrorPhrase ? context.m_ErrorPhrase(error.m_ErrorType) : std::nullopt)
    {
        const auto unit = history.at(entry.m_Captured.m_Utc).m_UnitNumber;
        auto text = collapse(render_error_phrase(*phrase, unit ? unit->format(context.m_UnitPrefix)
                                                               : std::string(context.m_UnitPrefix)));
        if (!text.empty())
        {
            return text;
        }
    }
    return name;
}

/// The name of an interaction's type: the snapshot taken at the tap when it has one, else a lookup by id.
Result<std::string, RenderError> interaction_label(const ExportContext& context, const InteractionEntry& entry)
{
    if (!entry.m_TypeLabel.empty())
    {
        return entry.m_TypeLabel;
    }
    const auto name = context.m_InteractionTypeName ? context.m_InteractionTypeName(entry.m_Type) : std::string_view{};
    if (name.empty())
    {
        return fail(RenderError::UNKNOWN_INTERACTION_TYPE);
    }
    return std::string(name);
}

/// The words of an interaction at the name level of the context. The pattern is the type's current one (a missing one
/// reads as the label).
std::string interaction_text(const ExportContext& context, const InteractionEntry& entry, const std::string& label)
{
    const std::optional<std::string> pattern =
        context.m_InteractionPattern ? context.m_InteractionPattern(entry.m_Type) : std::nullopt;

    // A person who is not in the list, or was forgotten, has no name and reads as "someone".
    std::vector<std::optional<std::string>> names;
    names.reserve(entry.m_People.size());
    for (const PersonId& id : entry.m_People)
    {
        names.push_back(context.m_PersonName ? context.m_PersonName(id) : std::nullopt);
    }
    const std::string people = render_people(names, context.m_NameLevel);
    return render_interaction_text(pattern, label, people, entry.m_Value);
}

/// A header value as the export prints it, from its stored text (empty text is an empty value).
Result<std::string, RenderError> display_value(const ExportContext& context, HeaderField field, std::string_view stored)
{
    if (stored.empty())
    {
        return std::string{};
    }
    switch (field)
    {
    case HeaderField::UNIT_NUMBER:
    {
        const auto unit = UnitNumber::parse_stored(stored);
        return unit ? unit->format(collapse(context.m_UnitPrefix)) : collapse(stored);
    }
    case HeaderField::LOCATION:
    {
        if (const auto id = Uuid::parse(stored))
        {
            return location_name(context, LocationId(*id));
        }
        return collapse(stored);
    }
    case HeaderField::SOFTWARE_VERSION:
    {
        const auto version = SoftwareVersion::parse_stored(stored);
        return version ? version->display() : collapse(stored);
    }
    case HeaderField::EXTRA_VERSIONS:
    {
        const auto versions = parse_extra_versions(stored);
        return versions ? summarize_extra_versions(*versions) : collapse(stored);
    }
    }
    return collapse(stored); // GCOVR_EXCL_LINE unreachable: every HeaderField is handled above
}

std::string field_label(const ExportContext& context, HeaderField field)
{
    switch (field)
    {
    case HeaderField::UNIT_NUMBER:
        return unit_label(collapse(context.m_UnitPrefix));
    case HeaderField::LOCATION:
        return std::string(export_format::LABEL_LOCATION);
    case HeaderField::SOFTWARE_VERSION:
        return std::string(export_format::LABEL_SOFTWARE_VERSION);
    case HeaderField::EXTRA_VERSIONS:
        return std::string(export_format::LABEL_EXTRA_VERSIONS);
    }
    return {}; // GCOVR_EXCL_LINE unreachable: every HeaderField is handled above
}

Result<std::string, RenderError> format_entry_time(const ExportContext& context, const Timestamp& when)
{
    if (context.m_Zones == nullptr)
    {
        return fail(RenderError::UNKNOWN_ZONE);
    }
    const auto local = context.m_Zones->to_local(when);
    if (!local)
    {
        return fail(RenderError::UNKNOWN_ZONE);
    }
    return format_time(*local, context.m_TimeFormat);
}

Result<std::string, RenderError> render_line(const Entry& entry, const HeaderHistory& history,
                                             const ExportContext& context)
{
    const auto time = format_entry_time(context, entry.m_Captured);
    if (!time)
    {
        return fail(time.error());
    }
    const auto words = render_entry_words(entry, history, context);
    if (!words)
    {
        return fail(words.error());
    }
    // Only an error line carries the prefix: the downstream ticket indexer reads `T|` and so never sees the others.
    std::string_view marker;
    if (std::holds_alternative<ErrorEntry>(entry.m_Body))
    {
        marker = context.m_ErrorPrefix;
    }
    else if (std::holds_alternative<InteractionEntry>(entry.m_Body))
    {
        marker = context.m_InteractionMarker;
    }
    std::string line = *time;
    for (const std::string_view part : {marker, std::string_view(words->m_Text)})
    {
        if (!part.empty())
        {
            line += ' ';
            line += part;
        }
    }
    if (!words->m_Note.empty())
    {
        line += export_format::ATTACHED_NOTE_SEPARATOR;
        line += words->m_Note;
    }
    return line;
}

Result<std::string, RenderError> render_totals(const Log& log, const ExportContext& context)
{
    EJ_PROFILE_ZONE("export: totals");
    std::vector<std::pair<ErrorTypeId, std::size_t>> counts;
    // A type's totals name is the snapshot of its first live entry in time order, so a rename mid-day does not split
    // the count; a type whose entries carry no snapshot is named by lookup.
    std::vector<std::pair<ErrorTypeId, std::string>> snapshots;
    const auto bump = [&counts](ErrorTypeId id)
    {
        const auto it = std::find_if(counts.begin(), counts.end(), [id](const auto& c) { return c.first == id; });
        if (it == counts.end())
        {
            counts.emplace_back(id, 1);
        }
        else
        {
            ++it->second;
        }
    };
    for (const Entry* entry : log.sorted_entries(false))
    {
        if (const auto* error = std::get_if<ErrorEntry>(&entry->m_Body))
        {
            bump(error->m_ErrorType);
            const auto has_snapshot = std::any_of(snapshots.begin(), snapshots.end(),
                                                  [error](const auto& s) { return s.first == error->m_ErrorType; });
            if (!has_snapshot && !error->m_ErrorTypeLabel.empty())
            {
                snapshots.emplace_back(error->m_ErrorType, error->m_ErrorTypeLabel);
            }
        }
    }
    if (counts.empty())
    {
        return std::string{};
    }

    // Declared order first, then anything else in order of first use.
    std::vector<std::pair<ErrorTypeId, std::size_t>> ordered;
    for (const ErrorTypeId declared : context.m_TotalsOrder)
    {
        const auto it =
            std::find_if(counts.begin(), counts.end(), [declared](const auto& c) { return c.first == declared; });
        if (it != counts.end() &&
            std::none_of(ordered.begin(), ordered.end(), [declared](const auto& c) { return c.first == declared; }))
        {
            ordered.push_back(*it);
        }
    }
    for (const auto& count : counts)
    {
        if (std::none_of(ordered.begin(), ordered.end(), [&count](const auto& c) { return c.first == count.first; }))
        {
            ordered.push_back(count);
        }
    }

    std::string out(export_format::TOTALS_PREFIX);
    for (std::size_t i = 0; i < ordered.size(); ++i)
    {
        const auto snapshot = std::find_if(snapshots.begin(), snapshots.end(),
                                           [&](const auto& s) { return s.first == ordered[i].first; });
        const auto name = snapshot != snapshots.end() ? Result<std::string, RenderError>(collapse(snapshot->second))
                                                      : error_type_name(context, ordered[i].first);
        if (!name)
        {
            return fail(name.error());
        }
        if (i != 0)
        {
            out += export_format::TOTALS_SEPARATOR;
        }
        out += *name;
        out += export_format::TOTALS_COUNT_SEPARATOR;
        out += std::to_string(ordered[i].second);
    }
    return out;
}

/// The line that counts the observations, in order of first use, or empty when the log has none. The name is the name
/// of the type, never a person's.
Result<std::string, RenderError> render_observation_totals(const Log& log, const ExportContext& context)
{
    struct TypeCount
    {
        InteractionTypeId m_Type;
        std::string m_Name;
        std::size_t m_Count = 0;
    };
    std::vector<TypeCount> counts;
    for (const Entry* entry : log.sorted_entries(false))
    {
        const auto* observation = std::get_if<InteractionEntry>(&entry->m_Body);
        if (observation == nullptr)
        {
            continue;
        }
        auto it = std::find_if(counts.begin(), counts.end(),
                               [observation](const TypeCount& c) { return c.m_Type == observation->m_Type; });
        if (it == counts.end())
        {
            it = counts.insert(counts.end(), TypeCount{.m_Type = observation->m_Type, .m_Name = {}, .m_Count = 0});
        }
        ++it->m_Count;
        // As for the errors, the first snapshot names the type, so that a rename mid-day does not split the count.
        if (it->m_Name.empty())
        {
            it->m_Name = observation->m_TypeLabel;
        }
    }
    if (counts.empty())
    {
        return std::string{};
    }

    std::string out(export_format::OBSERVATION_TOTALS_PREFIX);
    for (std::size_t i = 0; i < counts.size(); ++i)
    {
        std::string name = counts[i].m_Name;
        if (name.empty() && context.m_InteractionTypeName)
        {
            name = context.m_InteractionTypeName(counts[i].m_Type);
        }
        if (name.empty())
        {
            return fail(RenderError::UNKNOWN_INTERACTION_TYPE);
        }
        if (i != 0)
        {
            out += export_format::TOTALS_SEPARATOR;
        }
        // One line whatever the name holds: a setup file can carry a line break.
        out += collapse(name);
        out += export_format::TOTALS_COUNT_SEPARATOR;
        out += std::to_string(counts[i].m_Count);
    }
    return out;
}

} // namespace

Result<EntryWords, RenderError> render_entry_words(const Entry& entry, const HeaderHistory& history,
                                                   const ExportContext& context)
{
    EntryWords words;
    if (const auto* error = std::get_if<ErrorEntry>(&entry.m_Body))
    {
        const auto name = entry_type_name(context, *error);
        if (!name)
        {
            return fail(name.error());
        }
        words.m_Type = collapse(*name);
        words.m_Text = error_text(context, history, entry, *error, words.m_Type);
        if (!error->m_Details.empty())
        {
            words.m_Text += " (" + collapse(error_details_text(error->m_Details)) + ")";
        }
        words.m_Note = collapse(error->m_AttachedNote.value_or(std::string{}));
    }
    else if (const auto* note = std::get_if<NoteEntry>(&entry.m_Body))
    {
        if (note->m_Template)
        {
            const NoteTemplate* note_template = context.m_Template ? context.m_Template(*note->m_Template) : nullptr;
            if (note_template == nullptr)
            {
                return fail(RenderError::UNKNOWN_TEMPLATE);
            }
            words.m_Type = collapse(note_template->m_Name);
            words.m_Text = collapse(render_note(*note_template, note->m_Value));
        }
        else
        {
            words.m_Text = collapse(note->m_Value);
        }
    }
    else if (const auto* interaction = std::get_if<InteractionEntry>(&entry.m_Body))
    {
        const auto label = interaction_label(context, *interaction);
        if (!label)
        {
            return fail(label.error());
        }
        words.m_Type = collapse(*label);
        words.m_Text = collapse(interaction_text(context, *interaction, *label));
        words.m_Note = collapse(interaction->m_AttachedNote.value_or(std::string{}));
    }
    else
    {
        const auto& change = std::get<HeaderChangeEntry>(entry.m_Body);
        const auto old_value =
            display_value(context, change.m_Field, history.previous_value(entry).value_or(std::string{}));
        if (!old_value)
        {
            return fail(old_value.error());
        }
        const auto new_value = display_value(context, change.m_Field, change.m_NewValue);
        if (!new_value)
        {
            return fail(new_value.error());
        }
        words.m_Type = field_label(context, change.m_Field);
        words.m_Text = words.m_Type;
        words.m_Text += export_format::CHANGED_SUFFIX;
        words.m_Text += *old_value;
        words.m_Text += export_format::CHANGE_ARROW;
        words.m_Text += *new_value;
    }
    return words;
}

Result<std::string, RenderError> render_header(const Log& log, const ExportContext& context)
{
    const HeaderValues header = HeaderHistory(log).start();

    std::string location;
    if (header.m_Location)
    {
        if (header.m_Location->m_Id)
        {
            const auto name = location_name(context, *header.m_Location->m_Id);
            if (!name)
            {
                return fail(name.error());
            }
            location = *name;
        }
        else
        {
            location = collapse(header.m_Location->m_Text);
        }
    }

    std::string out;
    append_labelled(out, export_format::LABEL_TESTER, collapse(header.m_Tester));
    out += export_format::LINE_END;
    append_labelled(out, export_format::LABEL_DATE, format_date(header.m_LocalDate));
    out += export_format::LINE_END;
    append_labelled(out, unit_label(collapse(context.m_UnitPrefix)),
                    header.m_UnitNumber ? header.m_UnitNumber->format(collapse(context.m_UnitPrefix)) : std::string{});
    out += export_format::LINE_END;
    append_labelled(out, export_format::LABEL_LOCATION, location);
    out += export_format::LINE_END;
    append_labelled(out, export_format::LABEL_SOFTWARE_VERSION,
                    header.m_SoftwareVersion ? header.m_SoftwareVersion->display() : std::string{});
    // One line for each other version, after the software version; none for a log without any.
    for (const auto& extra : header.m_ExtraVersions)
    {
        out += export_format::LINE_END;
        append_labelled(out, extra_version_line_label(extra), extra_version_value_text(extra));
    }
    return out;
}

std::string render_interaction_export_line(std::string_view time, std::string_view marker, std::string_view text,
                                           const std::optional<std::string>& attached_note)
{
    std::string line(time);
    if (!marker.empty())
    {
        line += ' ';
        line += marker;
    }
    if (const auto body = collapse(text); !body.empty())
    {
        line += ' ';
        line += body;
    }
    if (attached_note)
    {
        if (const auto note = collapse(*attached_note); !note.empty())
        {
            line += export_format::ATTACHED_NOTE_SEPARATOR;
            line += note;
        }
    }
    return line;
}

Result<std::string, RenderError> render_entry_line(const Log& log, EntryId id, const ExportContext& context)
{
    const Entry* entry = log.find(id);
    if (entry == nullptr)
    {
        return fail(RenderError::UNKNOWN_ENTRY);
    }
    return render_line(*entry, HeaderHistory(log), context);
}

Result<std::string, RenderError> render_export(const Log& log, const ExportContext& context)
{
    EJ_PROFILE_ZONE("export: render log");
    auto out = render_header(log, context);
    if (!out)
    {
        return out;
    }

    const HeaderHistory history(log);
    bool first_line = true;
    for (const Entry* entry : log.sorted_entries(false))
    {
        const auto line = render_line(*entry, history, context);
        if (!line)
        {
            return fail(line.error());
        }
        *out += first_line ? "\n\n" : "\n";
        *out += *line;
        first_line = false;
    }

    if (context.m_IncludeTotals)
    {
        const auto totals = render_totals(log, context);
        if (!totals)
        {
            return fail(totals.error());
        }
        const auto observation_totals = render_observation_totals(log, context);
        if (!observation_totals)
        {
            return fail(observation_totals.error());
        }
        // A blank line, then the lines that have something to count.
        std::string_view separator = "\n\n";
        for (const std::string* line : {&*totals, &*observation_totals})
        {
            if (!line->empty())
            {
                *out += separator;
                *out += *line;
                separator = "\n";
            }
        }
    }
    return out;
}

} // namespace ej

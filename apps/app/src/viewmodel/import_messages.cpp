// SPDX-License-Identifier: GPL-3.0-or-later
#include "viewmodel/import_messages.hpp"

#include "error_journaling/error_details.hpp"

#include <QCoreApplication>
#include <algorithm>
#include <cstddef>
#include <string>

namespace ej::viewmodel
{

namespace
{

using Code = ConfigError::Code;
using Problem = ConfigError::Problem;

QString translate(const char* source)
{
    return QCoreApplication::translate("ej::viewmodel::ImportMessages", source);
}

QString text_of(const std::string& text)
{
    return QString::fromStdString(text);
}

/// The kind of thing a list holds, for one and for two or more ("Location", "Locations").
struct Noun
{
    QString m_One;
    QString m_Many;
};

Noun noun_of(const std::string& section)
{
    if (section == "error_types")
    {
        return {translate("Error type"), translate("Error types")};
    }
    if (section == "locations")
    {
        return {translate("Location"), translate("Locations")};
    }
    if (section == "observation_types" || section == "interaction_types")
    {
        return {translate("Observation type"), translate("Observation types")};
    }
    return {translate("Note template"), translate("Note templates")};
}

/// "the name" for a field of a list item; the field's own key when the app has no word for it.
QString field_name(const std::string& field)
{
    if (field == "name")
    {
        return translate("name");
    }
    if (field == "value_prompt")
    {
        return translate("question to ask");
    }
    if (field == "output_pattern" || field == "line_pattern")
    {
        return translate("line in the log");
    }
    if (field == "export_phrase")
    {
        return translate("phrase in the log");
    }
    if (field == "board_position")
    {
        return translate("board position");
    }
    if (field == "sort_order")
    {
        return translate("sort order");
    }
    if (field == "retired")
    {
        return translate("retired setting");
    }
    if (field == "icon")
    {
        return translate("icon name");
    }
    if (field == "id")
    {
        return translate("id");
    }
    return text_of(field);
}

/// The key itself of a field such as "time_format/seconds".
QString last_part(const std::string& field)
{
    const std::size_t slash = field.rfind('/');
    return text_of(slash == std::string::npos ? field : field.substr(slash + 1));
}

bool is_list_section(const std::string& section)
{
    return section == "error_types" || section == "locations" || section == "note_templates" ||
           section == "observation_types" || section == "interaction_types";
}

QString whole_file_message(const ConfigError& error)
{
    if (error.m_Section == "schema_version")
    {
        switch (error.m_Code)
        {
        case Code::MISSING_FIELD:
            return translate("The file does not show its setup version.");
        case Code::UNSUPPORTED_VERSION:
            return translate("A newer version of the app made this file. Update the app, then try again.");
        default:
            return translate("The setup version in the file is incorrect.");
        }
    }
    if (error.m_Section.empty())
    {
        switch (error.m_Code)
        {
        case Code::OUT_OF_RANGE:
            return translate("The file is too large to be a setup file.");
        case Code::WRONG_TYPE:
            return translate("The structure of the file is not the structure of a setup file.");
        default:
            return translate("The app could not read this as a setup file.");
        }
    }
    if (error.m_Problem == Problem::PEOPLE_IN_FILE)
    {
        return translate("The file has a list of people. This is not permitted in a setup file. Remove the list, then "
                         "add the people in the app.");
    }
    if (error.m_Code == Code::UNKNOWN_FIELD)
    {
        return translate("The file has a section this app does not use: \xE2\x80\x9C%1\xE2\x80\x9D.")
            .arg(text_of(error.m_Section));
    }
    return translate("A part of the setup is missing from the file.");
}

/// A phrase of an error type that does not work: the only placeholder there is {unit}.
QString phrase_message(const ConfigError& error)
{
    const qulonglong item = error.m_Item;
    switch (error.m_Problem)
    {
    case Problem::STRAY_BRACE:
        return translate("Error type %1: the phrase in the log has a stray curly bracket. Write {{ or }} to show one.")
            .arg(item);
    case Problem::REPEATED_PLACEHOLDER:
        return translate("Error type %1: the phrase in the log has {unit} more than once. It is allowed once.")
            .arg(item);
    default:
        return translate("Error type %1: the phrase in the log has a word in curly brackets the app does not know. "
                         "Only {unit} is allowed.")
            .arg(item);
    }
}

/// A problem with the board of a location, or with one of its tiles.
QString location_board_message(const ConfigError& error)
{
    const qulonglong item = error.m_Item;
    if (error.m_Field == "board")
    {
        return error.m_Code == Code::OUT_OF_RANGE
                   ? translate("Location %1: the board has more than %2 tiles.").arg(item).arg(CONFIG_BOARD_POSITIONS)
                   : translate("Location %1: the board is not written as a list.").arg(item);
    }
    return error.m_Code == Code::DUPLICATE
               ? translate("Location %1: the board has an error type more than once.").arg(item)
               : translate("Location %1: the board has an error type that is not in the file.").arg(item);
}

/// A problem with the details that an error type asks for, or with the name of one.
QString details_message(const ConfigError& error)
{
    const qulonglong item = error.m_Item;
    if (error.m_Problem == Problem::TOO_LONG)
    {
        return translate("Error type %1: the name of a detail is longer than %2 characters.")
            .arg(item)
            .arg(error.m_Limit);
    }
    if (error.m_Problem == Problem::EMPTY)
    {
        return translate("Error type %1: a detail has no name.").arg(item);
    }
    if (error.m_Code == Code::DUPLICATE)
    {
        return translate("Error type %1: two details have the same name.").arg(item);
    }
    if (error.m_Field == "details")
    {
        return error.m_Code == Code::OUT_OF_RANGE
                   ? translate("Error type %1: there are more than %2 details.")
                         .arg(item)
                         .arg(static_cast<int>(MAX_ERROR_DETAILS))
                   : translate("Error type %1: the details are not written as a list.").arg(item);
    }
    return translate("Error type %1: the name of a detail must be text on one line.").arg(item);
}

QString list_message(const ConfigError& error)
{
    const Noun noun = noun_of(error.m_Section);
    if (error.m_Item == 0)
    {
        // The list itself.
        switch (error.m_Code)
        {
        case Code::MISSING_FIELD:
            return translate("The file has no list of %1.").arg(noun.m_Many.toLower());
        case Code::OUT_OF_RANGE:
            return translate("There are too many %1 in the file. The maximum is %2.")
                .arg(noun.m_Many.toLower())
                .arg(static_cast<int>(CONFIG_MAX_ENTRIES_PER_LIST));
        default:
            return translate("The %1 are not in the form of a list.").arg(noun.m_Many.toLower());
        }
    }

    if (error.m_Field == "export_phrase" && error.m_Code == Code::BAD_PATTERN)
    {
        return phrase_message(error);
    }

    if (error.m_Section == "locations" && (error.m_Field == "board" || error.m_Field.starts_with("board/")))
    {
        return location_board_message(error);
    }

    if (error.m_Section == "error_types" && (error.m_Field == "details" || error.m_Field.starts_with("details/")))
    {
        return details_message(error);
    }

    const qulonglong item = error.m_Item;
    switch (error.m_Problem)
    {
    case Problem::EMPTY:
        return translate("%1 %2 has no %3.").arg(noun.m_One).arg(item).arg(field_name(error.m_Field));
    case Problem::TOO_LONG:
        return translate("%1 %2: the %3 is longer than %4 characters.")
            .arg(noun.m_One)
            .arg(item)
            .arg(field_name(error.m_Field))
            .arg(error.m_Limit);
    case Problem::NAME_TAKEN:
    {
        const qulonglong first = std::min<qulonglong>(error.m_Other, item);
        const qulonglong second = std::max<qulonglong>(error.m_Other, item);
        return translate("%1 %2 and %3 have the same name, %4.")
            .arg(noun.m_Many)
            .arg(first)
            .arg(second)
            .arg(text_of(error.m_Value));
    }
    case Problem::POSITION_TAKEN:
    {
        const qulonglong first = std::min<qulonglong>(error.m_Other, item);
        const qulonglong second = std::max<qulonglong>(error.m_Other, item);
        return translate("%1 %2 and %3 are both on board position %4.")
            .arg(noun.m_Many)
            .arg(first)
            .arg(second)
            .arg(text_of(error.m_Value));
    }
    case Problem::NO_PLACEHOLDER:
        return translate("%1 %2: the line in the log has no {value} for the answer.").arg(noun.m_One).arg(item);
    case Problem::STRAY_BRACE:
        return translate(
                   "%1 %2: the line in the log has one curly bracket without its pair. Write {{ or }} to show one.")
            .arg(noun.m_One)
            .arg(item);
    case Problem::UNKNOWN_PLACEHOLDER:
        return translate("%1 %2: the line in the log has an unknown word in curly brackets. Only {value} is permitted.")
            .arg(noun.m_One)
            .arg(item);
    case Problem::REPEATED_PLACEHOLDER:
        return translate(
                   "%1 %2: the line in the log has {person} or {value} more than one time. Use each only one time.")
            .arg(noun.m_One)
            .arg(item);
    case Problem::PEOPLE_IN_FILE:
    case Problem::OTHER:
        break;
    }

    switch (error.m_Code)
    {
    case Code::UNKNOWN_FIELD:
        if (error.m_Problem == Problem::PEOPLE_IN_FILE)
        {
            break;
        }
        return translate("%1 %2 has a setting this app does not use: \xE2\x80\x9C%3\xE2\x80\x9D.")
            .arg(noun.m_One)
            .arg(item)
            .arg(text_of(error.m_Field));
    case Code::BAD_ID:
        return translate("%1 %2 has an incorrect id.").arg(noun.m_One).arg(item);
    case Code::DUPLICATE:
        return translate("%1 %2 has the same id as a different one.").arg(noun.m_One).arg(item);
    case Code::WRONG_TYPE:
        if (error.m_Field.empty())
        {
            return translate("%1 %2 is not in the form of an entry.").arg(noun.m_One).arg(item);
        }
        return translate("%1 %2: the %3 has an incorrect type of value.")
            .arg(noun.m_One)
            .arg(item)
            .arg(field_name(error.m_Field));
    case Code::OUT_OF_RANGE:
        if (error.m_Field == "board_position")
        {
            return translate("%1 %2: the board position must be from 1 to 11.").arg(noun.m_One).arg(item);
        }
        if (error.m_Field == "icon")
        {
            return translate("%1 %2: the icon name can use only lower-case letters, digits and dashes.")
                .arg(noun.m_One)
                .arg(item);
        }
        break;
    default:
        break;
    }
    return translate("%1 %2: the %3 is incorrect.").arg(noun.m_One).arg(item).arg(field_name(error.m_Field));
}

/// A problem with the list of environments of a unit (PRF-11) or with one of its names; `m_Item` is 0 for the list.
QString environments_message(const ConfigError& error)
{
    const qulonglong item = error.m_Item;
    if (item == 0)
    {
        if (error.m_Problem == Problem::EMPTY)
        {
            return translate("The list of environments is empty. Add a minimum of one, for example prod.");
        }
        if (error.m_Code == Code::WRONG_TYPE)
        {
            return translate("The environments are not in the form of a list of names.");
        }
        return translate("There are too many environments in the file. The maximum is %1.")
            .arg(static_cast<int>(CONFIG_MAX_ENTRIES_PER_LIST));
    }
    switch (error.m_Problem)
    {
    case Problem::EMPTY:
        return translate("Environment %1 has no name.").arg(item);
    case Problem::TOO_LONG:
        return translate("Environment %1 is longer than %2 characters.").arg(item).arg(error.m_Limit);
    case Problem::NAME_TAKEN:
    {
        const qulonglong first = std::min<qulonglong>(error.m_Other, item);
        const qulonglong second = std::max<qulonglong>(error.m_Other, item);
        return translate("Environments %1 and %2 have the same name, %3.")
            .arg(first)
            .arg(second)
            .arg(text_of(error.m_Value));
    }
    default:
        break;
    }
    if (error.m_Code == Code::WRONG_TYPE)
    {
        return translate("Environment %1 is not in the form of text.").arg(item);
    }
    return translate(
               "Environment %1 can use only lower-case letters, digits and dashes, and cannot start or end with a "
               "dash.")
        .arg(item);
}

QString preferences_message(const ConfigError& error)
{
    const std::string& field = error.m_Field;
    if (field.empty())
    {
        if (error.m_Code == Code::MISSING_FIELD)
        {
            return translate("The file has no preferences.");
        }
        return translate("The structure of the preferences is incorrect.");
    }
    if (error.m_Code == Code::UNKNOWN_FIELD)
    {
        return translate("The preferences have a setting this app does not use: \xE2\x80\x9C%1\xE2\x80\x9D.")
            .arg(last_part(field));
    }
    if (field == "unit_environments")
    {
        return environments_message(error);
    }
    if (field == "facilitator" || field == "unit_prefix")
    {
        const QString name = field == "facilitator" ? translate("tester") : translate("unit prefix");
        if (error.m_Problem == Problem::EMPTY)
        {
            return translate("The %1 is missing.").arg(name);
        }
        if (error.m_Problem == Problem::TOO_LONG)
        {
            return translate("The %1 is longer than %2 characters.").arg(name).arg(error.m_Limit);
        }
        if (field == "unit_prefix" && error.m_Code == Code::OUT_OF_RANGE)
        {
            return translate(
                "Use only letters in the unit prefix, for example UNIT. The app adds the dash and the number.");
        }
        return translate("The %1 is incorrect.").arg(name);
    }
    if (field == "error_prefix")
    {
        if (error.m_Problem == Problem::TOO_LONG)
        {
            return translate("The error prefix is longer than %1 characters.").arg(error.m_Limit);
        }
        if (error.m_Code == Code::WRONG_TYPE)
        {
            return translate("The error prefix must be text.");
        }
        return translate("The error prefix must be on one line, with no tab or line break.");
    }
    if (field == "time_format/style")
    {
        return translate("The clock style must be 24h or 12h.");
    }
    if (field == "time_format/meridiem")
    {
        return translate("The AM and PM style must be upper or lower.");
    }
    if (field == "time_format/seconds" || field == "include_totals")
    {
        return translate("The \xE2\x80\x9C%1\xE2\x80\x9D setting must be true or false.").arg(last_part(field));
    }
    if (field == "time_format")
    {
        return translate("The structure of the time format is incorrect.");
    }
    return translate("The setting \xE2\x80\x9C%1\xE2\x80\x9D is incorrect.").arg(last_part(field));
}

} // namespace

QString plain_import_message(const ConfigError& error)
{
    if (is_list_section(error.m_Section))
    {
        return list_message(error);
    }
    if (error.m_Section == "preferences")
    {
        return preferences_message(error);
    }
    return whole_file_message(error);
}

} // namespace ej::viewmodel

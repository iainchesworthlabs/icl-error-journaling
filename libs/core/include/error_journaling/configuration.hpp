// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "error_journaling/export_format.hpp"
#include "error_journaling/ids.hpp"
#include "error_journaling/interaction.hpp"
#include "error_journaling/note_template.hpp"
#include "error_journaling/result.hpp"
#include "error_journaling/time_format.hpp"

#include <array>
#include <cstddef>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace ej
{

inline constexpr int CONFIG_SCHEMA_VERSION = 1;

/// Limits on an imported file, so reading one never does unbounded work.
inline constexpr std::size_t CONFIG_MAX_BYTES = 1024 * 1024;
inline constexpr std::size_t CONFIG_MAX_ENTRIES_PER_LIST = 500;
inline constexpr int CONFIG_BOARD_POSITIONS = 11;

struct ErrorType
{
    ErrorTypeId m_Id;
    std::string m_Name;
    bool m_Retired = false;
    /// 1 to 11 on the capture board, or none. A retired type keeps its value but is left out of the layout.
    std::optional<int> m_BoardPosition;
    /// What the log writes after the prefix in place of the name, or none for the name (`error_phrase.hpp`).
    std::optional<std::string> m_ExportPhrase = std::nullopt;
    /// The names of the details that the app asks for after a tap, in order, at most `MAX_ERROR_DETAILS`.
    std::vector<std::string> m_Details = {};

    friend bool operator==(const ErrorType&, const ErrorType&) = default;
};

/// The type on each position (index `p - 1` for position `p`) of a board that belongs to one location; none for an
/// empty tile. A type that has been retired since keeps its place here and is left out when the board is shown.
using LocationBoard = std::array<std::optional<ErrorTypeId>, CONFIG_BOARD_POSITIONS>;

struct Location
{
    LocationId m_Id;
    std::string m_Name;
    int m_SortOrder = 0;
    bool m_Retired = false;
    /// The board of this location, or none when it uses the common one (`ErrorType::m_BoardPosition`).
    std::optional<LocationBoard> m_Board = std::nullopt;

    friend bool operator==(const Location&, const Location&) = default;
};

/// The environments that the picker of Today's details offers when a setup file does not name its own: "prod" and
/// "dev" (PRF-11). "None" is not in the list: it is always the first choice.
[[nodiscard]] inline std::vector<std::string> default_unit_environments()
{
    return {"prod", "dev"};
}

/// What is wrong with a text offered as the error prefix (PRF-13), after its leading and trailing spaces are trimmed.
enum class ErrorPrefixProblem
{
    NONE,
    TOO_LONG,
    CONTROL_CHARACTER ///< a line break, a tab or another control character
};

/// The text without its leading and trailing spaces.
[[nodiscard]] std::string trim_error_prefix(std::string_view text);

/// Whether a (trimmed) text may be the error prefix: at most export_format::MAX_ERROR_PREFIX_CHARACTERS characters
/// (UTF-8 code points), and no line break, tab or other control character. The empty text is allowed.
[[nodiscard]] ErrorPrefixProblem error_prefix_problem(std::string_view trimmed);

struct Configuration
{
    std::string m_Tester;
    std::string m_UnitPrefix;
    /// The choices for the environment of a unit, in the order the picker shows them (PRF-11). Never empty in a
    /// configuration read from a file. The file's optional `unit_environments` key replaces the default.
    std::vector<std::string> m_UnitEnvironments = default_unit_environments();
    TimeFormat m_TimeFormat;
    bool m_IncludeTotals = false;
    /// The text before the error name on an error line of the export (PRF-13). "T|" unless the tester changed it;
    /// may be empty. The setup file's optional `error_prefix` key replaces the default.
    std::string m_ErrorPrefix = std::string(export_format::DEFAULT_ERROR_PREFIX);
    std::vector<ErrorType> m_ErrorTypes;
    std::vector<Location> m_Locations;
    std::vector<NoteTemplate> m_Templates;
    /// The tiles of the optional second board. The pattern of each type is its line, so there is no separate list of
    /// interaction templates. Empty when the file has no `interaction_types` key. Never holds a person.
    std::vector<InteractionType> m_InteractionTypes;
    /// The file's optional `interactions_board_enabled`. No value when the file does not say: the importing app then
    /// leaves its own setting as it is.
    std::optional<bool> m_InteractionsBoardEnabled;
};

struct ConfigError
{
    enum class Code
    {
        MALFORMED_JSON,
        WRONG_TYPE,
        MISSING_FIELD,
        UNKNOWN_FIELD,
        UNSUPPORTED_VERSION,
        DUPLICATE,
        OUT_OF_RANGE,
        BAD_PATTERN,
        BAD_ID
    };

    /// Which problem it is, finer than `m_Code`: what a screen needs to put it in a sentence of its own.
    enum class Problem
    {
        OTHER,
        EMPTY,                // a required value is missing or blank
        TOO_LONG,             // longer than `m_Limit` characters
        NAME_TAKEN,           // `m_Value` is also the name of item `m_Other`
        POSITION_TAKEN,       // board position `m_Value` is also used by item `m_Other`
        NO_PLACEHOLDER,       // a pattern without {value}
        STRAY_BRACE,          // a pattern with a brace that is not closed or doubled
        UNKNOWN_PLACEHOLDER,  // a pattern with a placeholder it does not know
        REPEATED_PLACEHOLDER, // a line or a phrase with a placeholder twice
        PEOPLE_IN_FILE        // a `people` or `residents` key: a setup file never holds people
    };

    Code m_Code = Code::MALFORMED_JSON;
    std::string m_Path;    // JSON pointer, e.g. "/error_types/3/name"; empty for the whole file
    std::string m_Message; // plain English for the person who prepared the file

    // The same problem as data, so that the app can say it in its own words. All are worked out from the path except
    // `m_Problem`, `m_Other`, `m_Value` and `m_Limit`.
    Problem m_Problem = Problem::OTHER;
    std::string m_Section;   // "preferences", "error_types", "locations", "note_templates", "interaction_types" or ""
                             // (the whole file)
    std::size_t m_Item = 0;  // the 1-based place of the item in its list, or 0
    std::string m_Field;     // the key concerned, e.g. "name" or "time_format/style"
    std::size_t m_Other = 0; // the 1-based place of the other item, for NAME_TAKEN and POSITION_TAKEN
    std::string m_Value;     // the name or the position that is taken
    int m_Limit = 0;         // the most characters, for TOO_LONG
};

/// Reads a configuration file (UTF-8, a leading byte-order mark is accepted). Every problem found is returned, in file
/// order, not just the first. Files over `CONFIG_MAX_BYTES` or with more than `CONFIG_MAX_ENTRIES_PER_LIST` entries in
/// a list are rejected.
[[nodiscard]] Result<Configuration, std::vector<ConfigError>> import_configuration(std::string_view json);

/// Stable key order, two-space indent, LF, `schema_version` first, one trailing newline. The `unit_environments` key is
/// written only when the list differs from `default_unit_environments()`.
[[nodiscard]] std::string export_configuration(const Configuration& configuration);

} // namespace ej

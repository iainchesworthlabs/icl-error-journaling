// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "error_journaling/result.hpp"

#include <cstddef>
#include <string>
#include <string_view>
#include <vector>

namespace ej
{

/// An error type asks for at most this many details, and an entry holds at most this many.
inline constexpr std::size_t MAX_ERROR_DETAILS = 2;
inline constexpr std::size_t MAX_DETAIL_NAME_CODE_POINTS = 40;
inline constexpr std::size_t MAX_DETAIL_VALUE_CODE_POINTS = 200;

/// One answer that an error entry holds, for example "Expected" and "task 2". The name is a snapshot, like the name of
/// the error type: the entry reads the same after the type asks for something else.
struct ErrorDetail
{
    std::string m_Name;
    std::string m_Value;

    friend bool operator==(const ErrorDetail&, const ErrorDetail&) = default;
};

using ErrorDetails = std::vector<ErrorDetail>;

enum class ErrorDetailsProblem
{
    EMPTY,
    TOO_LONG,
    CONTROL_CHARACTER, ///< a line break, a tab or another control character, or text that is not UTF-8
    REPEATED_NAME,
    TOO_MANY,
    MALFORMED ///< stored text that is not a list of details
};

/// Whether an error type can ask for a detail with this name.
[[nodiscard]] Result<void, ErrorDetailsProblem> validate_detail_name(std::string_view name);

/// Whether an entry can hold these details: each has a name and a value on one line, and no name comes twice.
[[nodiscard]] Result<void, ErrorDetailsProblem> validate_error_details(const ErrorDetails& details);

/// The details as one text, as the journal and the database hold them: a line for each, the name, a tab, the value.
/// Empty for none. The details must be valid.
[[nodiscard]] std::string stored_error_details(const ErrorDetails& details);

/// The inverse of `stored_error_details`. Anything that it would not write is refused, the empty text included.
[[nodiscard]] Result<ErrorDetails, ErrorDetailsProblem> parse_error_details(std::string_view stored);

/// "Expected: task 2, Actual: task 3", as the export line has it between brackets. Empty for none.
[[nodiscard]] std::string error_details_text(const ErrorDetails& details);

} // namespace ej

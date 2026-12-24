// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "error_journaling/result.hpp"

#include <string>
#include <string_view>

namespace ej
{

enum class ErrorPhraseError
{
    EMPTY,
    UNBALANCED_BRACE,
    UNKNOWN_PLACEHOLDER,
    REPEATED_PLACEHOLDER
};

/// The phrase that the log writes in place of the name of an error type, for example "{unit} gave a wrong response".
/// The only placeholder is {unit}, at most once; a literal brace is written {{ or }}. A phrase without it is allowed.
[[nodiscard]] Result<void, ErrorPhraseError> validate_error_phrase(std::string_view phrase);

/// The phrase with the unit in its place. Total: a phrase that does not validate keeps its stray braces as they are.
[[nodiscard]] std::string render_error_phrase(std::string_view phrase, std::string_view unit);

} // namespace ej

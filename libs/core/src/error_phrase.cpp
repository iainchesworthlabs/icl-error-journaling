// SPDX-License-Identifier: GPL-3.0-or-later
#include "error_journaling/error_phrase.hpp"

#include "pattern.hpp"

#include <array>

namespace ej
{

namespace
{

PatternExpansion expand(std::string_view phrase, std::string_view unit)
{
    std::array slots{PatternSlot{.m_Placeholder = "{unit}", .m_Text = unit}};
    return expand_pattern(phrase, slots);
}

} // namespace

Result<void, ErrorPhraseError> validate_error_phrase(std::string_view phrase)
{
    if (phrase.empty())
    {
        return fail(ErrorPhraseError::EMPTY);
    }
    if (const auto expansion = expand(phrase, {}); expansion.m_Problem)
    {
        switch (*expansion.m_Problem)
        {
        case PatternProblem::UNBALANCED_BRACE:
            return fail(ErrorPhraseError::UNBALANCED_BRACE);
        case PatternProblem::UNKNOWN_PLACEHOLDER:
            return fail(ErrorPhraseError::UNKNOWN_PLACEHOLDER);
        case PatternProblem::REPEATED_PLACEHOLDER:
            return fail(ErrorPhraseError::REPEATED_PLACEHOLDER);
        }
    }
    return {};
}

std::string render_error_phrase(std::string_view phrase, std::string_view unit)
{
    return expand(phrase, unit).m_Text;
}

} // namespace ej

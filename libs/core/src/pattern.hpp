// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <cstddef>
#include <optional>
#include <span>
#include <string>
#include <string_view>

namespace ej
{

/// A placeholder of a pattern, with its braces (`{unit}`), and the text that goes in its place.
struct PatternSlot
{
    std::string_view m_Placeholder;
    std::string_view m_Text;
    std::size_t m_Count = 0; ///< how often the pattern holds it, filled in by `expand_pattern`
};

enum class PatternProblem
{
    UNBALANCED_BRACE,
    UNKNOWN_PLACEHOLDER,
    REPEATED_PLACEHOLDER
};

struct PatternExpansion
{
    std::string m_Text;
    std::optional<PatternProblem> m_Problem; ///< the first problem; the scan carries on
};

/// One scanner for validation and rendering, so they cannot disagree about what a pattern means. A literal brace is
/// written {{ or }}. Total: a pattern with a problem keeps its stray braces as they are.
[[nodiscard]] PatternExpansion expand_pattern(std::string_view pattern, std::span<PatternSlot> slots);

} // namespace ej

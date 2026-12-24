// SPDX-License-Identifier: GPL-3.0-or-later
#include "pattern.hpp"

#include <algorithm>

namespace ej
{

PatternExpansion expand_pattern(std::string_view pattern, std::span<PatternSlot> slots)
{
    PatternExpansion result;
    const auto problem = [&result](PatternProblem found)
    {
        if (!result.m_Problem)
        {
            result.m_Problem = found;
        }
    };
    for (std::size_t i = 0; i < pattern.size();)
    {
        const char c = pattern[i];
        if ((c == '{' || c == '}') && i + 1 < pattern.size() && pattern[i + 1] == c)
        {
            result.m_Text += c;
            i += 2;
            continue;
        }
        if (c == '{')
        {
            const auto rest = pattern.substr(i);
            const auto slot = std::ranges::find_if(slots, [rest](const PatternSlot& candidate)
                                                   { return rest.starts_with(candidate.m_Placeholder); });
            if (slot != slots.end())
            {
                result.m_Text += slot->m_Text;
                if (++slot->m_Count > 1)
                {
                    problem(PatternProblem::REPEATED_PLACEHOLDER);
                }
                i += slot->m_Placeholder.size();
                continue;
            }
            problem(rest.find('}') == std::string_view::npos ? PatternProblem::UNBALANCED_BRACE
                                                             : PatternProblem::UNKNOWN_PLACEHOLDER);
        }
        else if (c == '}')
        {
            problem(PatternProblem::UNBALANCED_BRACE);
        }
        result.m_Text += c;
        ++i;
    }
    return result;
}

} // namespace ej

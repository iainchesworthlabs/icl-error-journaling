// SPDX-License-Identifier: GPL-3.0-or-later
#include "error_journaling/interaction.hpp"

#include "pattern.hpp"

#include <algorithm>
#include <array>
#include <utility>

namespace ej
{

namespace
{

bool is_ascii_space(char c)
{
    return c == ' ' || c == '\t' || c == '\n' || c == '\r' || c == '\f' || c == '\v';
}

std::string_view trim(std::string_view text)
{
    while (!text.empty() && is_ascii_space(text.front()))
    {
        text.remove_prefix(1);
    }
    while (!text.empty() && is_ascii_space(text.back()))
    {
        text.remove_suffix(1);
    }
    return text;
}

struct Expansion
{
    std::string m_Text;
    std::size_t m_People = 0;
    std::size_t m_Values = 0;
    std::optional<PatternProblem> m_Problem;
};

Expansion expand(std::string_view pattern, std::string_view people, std::string_view value)
{
    std::array slots{PatternSlot{.m_Placeholder = "{person}", .m_Text = people},
                     PatternSlot{.m_Placeholder = "{value}", .m_Text = value}};
    auto expanded = expand_pattern(pattern, slots);
    return {.m_Text = std::move(expanded.m_Text),
            .m_People = slots[0].m_Count,
            .m_Values = slots[1].m_Count,
            .m_Problem = expanded.m_Problem};
}

} // namespace

std::string_view interaction_asks_key(InteractionAsks asks)
{
    switch (asks)
    {
    case InteractionAsks::NOTHING:
        return "nothing";
    case InteractionAsks::PERSON:
        return "person";
    case InteractionAsks::TEXT:
        return "text";
    }
    return {};
}

std::optional<InteractionAsks> interaction_asks_from_key(std::string_view key)
{
    for (const InteractionAsks asks : {InteractionAsks::NOTHING, InteractionAsks::PERSON, InteractionAsks::TEXT})
    {
        if (interaction_asks_key(asks) == key)
        {
            return asks;
        }
    }
    return std::nullopt;
}

Result<void, InteractionPatternError> validate_interaction_pattern(std::string_view pattern)
{
    if (pattern.empty())
    {
        return fail(InteractionPatternError::EMPTY);
    }
    if (const auto expansion = expand(pattern, {}, {}); expansion.m_Problem)
    {
        switch (*expansion.m_Problem)
        {
        case PatternProblem::UNBALANCED_BRACE:
            return fail(InteractionPatternError::UNBALANCED_BRACE);
        case PatternProblem::UNKNOWN_PLACEHOLDER:
            return fail(InteractionPatternError::UNKNOWN_PLACEHOLDER);
        case PatternProblem::REPEATED_PLACEHOLDER:
            return fail(InteractionPatternError::REPEATED_PLACEHOLDER);
        }
    }
    return {};
}

InteractionAsks interaction_asks_for(const std::optional<std::string>& pattern)
{
    if (!pattern)
    {
        return InteractionAsks::NOTHING;
    }
    const auto expansion = expand(*pattern, {}, {});
    if (expansion.m_People != 0)
    {
        return InteractionAsks::PERSON;
    }
    return expansion.m_Values != 0 ? InteractionAsks::TEXT : InteractionAsks::NOTHING;
}

std::string render_interaction_text(const std::optional<std::string>& pattern, std::string_view type_label,
                                    std::string_view people_text, const std::optional<std::string>& value)
{
    if (!pattern)
    {
        return std::string(type_label);
    }
    return expand(*pattern, people_text, value ? trim(*value) : std::string_view{}).m_Text;
}

Result<void, PickError> add_person_pick(std::vector<PersonId>& people, PersonId person)
{
    if (std::ranges::find(people, person) != people.end())
    {
        return {};
    }
    if (people.size() >= MAX_PEOPLE_PER_INTERACTION)
    {
        return fail(PickError::TOO_MANY_PEOPLE);
    }
    people.push_back(person);
    return {};
}

} // namespace ej

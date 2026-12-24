// SPDX-License-Identifier: GPL-3.0-or-later
#include "error_journaling/error_counts.hpp"

#include <algorithm>
#include <variant>

namespace ej
{

std::optional<std::chrono::year_month_day> first_day_of(CountRange range, std::chrono::year_month_day today)
{
    using std::chrono::days;
    using std::chrono::sys_days;
    switch (range)
    {
    case CountRange::LAST_7_DAYS:
        return sys_days{today} - days{6};
    case CountRange::LAST_30_DAYS:
        return sys_days{today} - days{29};
    case CountRange::ALL:
        break;
    }
    return std::nullopt;
}

void ErrorCounts::add(const Log& log)
{
    for (const Entry& entry : log.entries())
    {
        const auto* error = std::get_if<ErrorEntry>(&entry.m_Body);
        if (error == nullptr || entry.m_Deleted)
        {
            continue;
        }
        auto it = std::ranges::find(m_Counts, error->m_ErrorType, [](const TypeCount& c) { return c.m_Count.m_Type; });
        if (it == m_Counts.end())
        {
            it = m_Counts.insert(m_Counts.end(), TypeCount{.m_Count = {.m_Type = error->m_ErrorType, .m_Name = {}}});
        }
        ++it->m_Count.m_Count;
        if (!error->m_ErrorTypeLabel.empty() && (it->m_Count.m_Name.empty() || entry.m_Captured.m_Utc >= it->m_NamedAt))
        {
            it->m_Count.m_Name = error->m_ErrorTypeLabel;
            it->m_NamedAt = entry.m_Captured.m_Utc;
        }
    }
}

std::size_t ErrorCounts::total() const
{
    std::size_t total = 0;
    for (const TypeCount& count : m_Counts)
    {
        total += count.m_Count.m_Count;
    }
    return total;
}

std::vector<ErrorCount> ErrorCounts::sorted() const
{
    std::vector<ErrorCount> out;
    out.reserve(m_Counts.size());
    for (const TypeCount& count : m_Counts)
    {
        out.push_back(count.m_Count);
    }
    std::ranges::stable_sort(out, [](const ErrorCount& a, const ErrorCount& b)
                             { return a.m_Count != b.m_Count ? a.m_Count > b.m_Count : a.m_Name < b.m_Name; });
    return out;
}

} // namespace ej

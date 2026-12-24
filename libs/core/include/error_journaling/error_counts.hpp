// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "error_journaling/ids.hpp"
#include "error_journaling/log.hpp"

#include <chrono>
#include <cstddef>
#include <optional>
#include <string>
#include <vector>

namespace ej
{

/// The days that the page of counts covers. Both ranges of days include today.
enum class CountRange
{
    LAST_7_DAYS,
    LAST_30_DAYS,
    ALL
};

/// The first log date in the range, or none when every day is in it.
[[nodiscard]] std::optional<std::chrono::year_month_day> first_day_of(CountRange range,
                                                                      std::chrono::year_month_day today);

struct ErrorCount
{
    ErrorTypeId m_Type;
    /// The name in the latest entry that has one; empty when none has. The current name is the caller's to look up.
    std::string m_Name;
    std::size_t m_Count = 0;
};

/// The number of errors of each type over several logs. Add the logs in any order, one at a time, so that no more than
/// one has to be in memory.
class ErrorCounts
{
public:
    /// Counts the live errors of a log.
    void add(const Log& log);

    [[nodiscard]] std::size_t total() const;

    /// The most frequent type first; types with the same count are in the order of their names.
    [[nodiscard]] std::vector<ErrorCount> sorted() const;

private:
    struct TypeCount
    {
        ErrorCount m_Count;
        UtcMillis m_NamedAt{};
    };

    std::vector<TypeCount> m_Counts;
};

} // namespace ej

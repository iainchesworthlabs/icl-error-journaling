// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "error_journaling/export_renderer.hpp"
#include "fake_time_zone_provider.hpp"
#include "storage_samples.hpp"
#include "support/fake_sources.hpp"
#include "support/manual_storage_gateway.hpp"
#include "support/memory_storage.hpp"
#include "support/test_environment.hpp"

#include <catch2/catch_test_macros.hpp>

#include <algorithm>
#include <chrono>
#include <cstdint>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace ej::test
{

/// What the tests of the pages over several days share: the sample configuration, an in-memory store with a manual
/// gateway, and a way to put logs in it. It is Saturday 7 November 2026, 16:00 in Melbourne.
class RangeRig
{
public:
    RangeRig()
    {
        m_Configuration.set(sample_configuration());
        m_World.m_Clock.set_wall(utc(2026, 11, 7, 5, 0));
    }

    /// Adds a log with one entry for each name of `labels`, and archives it unless it is `open`. Add them oldest first.
    LogId add(int year, unsigned month, unsigned day, const std::vector<std::string>& labels, bool open = false)
    {
        HeaderValues header = sample_header();
        header.m_LocalDate = std::chrono::year{year} / std::chrono::month{month} / std::chrono::day{day};
        const auto id = sample_id<LogId>(++m_Logs);
        REQUIRE(m_Storage.memory().create_log(id, header));
        int minute = 0;
        for (const std::string& label : labels)
        {
            Entry entry = sample_error(++m_Entries, 0, label);
            entry.m_Captured = Timestamp{utc(year, month, day, 1, minute++), "Australia/Melbourne"};
            std::get<ErrorEntry>(entry.m_Body).m_ErrorType = type_named(label);
            REQUIRE(m_Storage.memory().add_entry(id, entry));
        }
        if (!open)
        {
            REQUIRE(m_Storage.memory().archive_log(id));
        }
        m_World.m_Clock.advance(std::chrono::seconds{1});
        return id;
    }

    /// The type of the sample setup with this name; for another name, a type that the setup does not have.
    static ErrorTypeId type_named(std::string_view name)
    {
        const Configuration configuration = sample_configuration();
        const auto it = std::ranges::find(configuration.m_ErrorTypes, name, &ErrorType::m_Name);
        return it == configuration.m_ErrorTypes.end() ? sample_id<ErrorTypeId>(900) : it->m_Id;
    }

    TestEnvironment m_World;
    FakeConfigurationSource m_Configuration;
    MemoryStorage m_Storage{m_World.m_Clock};
    ManualStorageGateway m_Gateway{m_Storage.context()};

private:
    std::uint64_t m_Logs = 0;
    std::uint64_t m_Entries = 0;
};

} // namespace ej::test

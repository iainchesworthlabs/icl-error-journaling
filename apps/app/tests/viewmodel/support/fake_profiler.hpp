// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "viewmodel/developer_model.hpp"

#include <QStringList>
#include <chrono>

namespace ej::test
{

/// A profiler that opens no port, for the DeveloperModel. It outlives the model that uses its hooks. The address is one
/// of those kept for documentation (RFC 5737).
struct FakeProfiler
{
    bool m_Available = true;
    bool m_Started = false;
    bool m_Connected = false;
    int m_Starts = 0;
    int m_Listens = 0;
    std::chrono::milliseconds m_Waited{0};
    QStringList m_Addresses{QStringLiteral("192.0.2.78")};

    viewmodel::Profiler hooks()
    {
        viewmodel::Profiler profiler;
        profiler.available = [this] { return m_Available; };
        profiler.start = [this]
        {
            m_Started = true;
            ++m_Starts;
        };
        profiler.started = [this] { return m_Started; };
        profiler.connected = [this] { return m_Connected; };
        profiler.wait_for_connection = [this](std::chrono::milliseconds timeout)
        {
            m_Waited = timeout;
            return m_Connected;
        };
        profiler.listen_again = [this] { ++m_Listens; };
        profiler.addresses = [this] { return m_Addresses; };
        return profiler;
    }
};

} // namespace ej::test

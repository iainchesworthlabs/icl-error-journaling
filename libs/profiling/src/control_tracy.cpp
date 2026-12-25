// SPDX-License-Identifier: GPL-3.0-or-later
// profiling::start and the rest with Tracy's client (cmake/ports/tracy: on demand, manual lifetime).
#include "error_journaling/profiling/control.hpp"
#include "network_addresses.hpp"

#include <tracy/Tracy.hpp>

#include <QString>
#include <QStringList>
#include <mutex>
#include <thread>

namespace ej::profiling
{

bool available() noexcept
{
    return true;
}

void start()
{
    static std::once_flag once;
    std::call_once(once, [] { tracy::StartupProfiler(); });
}

void listen_again()
{
    if (started())
    {
        tracy::ListenAgain(); // cmake/ports/tracy/listen-again.patch
    }
}

bool started() noexcept
{
    return TracyIsStarted;
}

bool connected() noexcept
{
    return TracyIsStarted && TracyIsConnected;
}

bool wait_for_connection(std::chrono::milliseconds timeout)
{
    if (!started())
    {
        return false;
    }
    // Tracy says nothing when a profiler connects, so the connection is looked at every few milliseconds.
    constexpr std::chrono::milliseconds LOOK_EVERY{10};
    const auto deadline = std::chrono::steady_clock::now() + timeout;
    while (!connected())
    {
        if (std::chrono::steady_clock::now() >= deadline)
        {
            return false;
        }
        std::this_thread::sleep_for(LOOK_EVERY);
    }
    return true;
}

std::vector<std::string> addresses()
{
    std::vector<std::string> found;
    for (const QString& address : device_addresses())
    {
        found.push_back(address.toStdString());
    }
    return found;
}

} // namespace ej::profiling

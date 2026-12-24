// SPDX-License-Identifier: GPL-3.0-or-later
// profiling::start and the rest in a build without Tracy: nothing to start.
#include "error_journaling/profiling/control.hpp"

namespace ej::profiling
{

bool available() noexcept
{
    return false;
}

void start() {}

void listen_again() {}

bool started() noexcept
{
    return false;
}

bool connected() noexcept
{
    return false;
}

bool wait_for_connection(std::chrono::milliseconds /*timeout*/)
{
    return false;
}

std::vector<std::string> addresses()
{
    return {};
}

} // namespace ej::profiling

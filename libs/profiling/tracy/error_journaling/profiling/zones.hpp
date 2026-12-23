// SPDX-License-Identifier: GPL-3.0-or-later
// The profiling macros with Tracy's client (libs/profiling/CMakeLists.txt picks this directory when ICL_ENABLE_TRACY
// is on; ../../none/ has the same names, empty). docs/profiling.md says where zones go and how they are named.
//
// The client is built with TRACY_MANUAL_LIFETIME (cmake/ports/tracy), so it does not exist until profiling::start(),
// and touching it before then is an error. Every macro here asks TracyIsStarted first: one atomic load when profiling
// is off.
#pragma once

#include <tracy/Tracy.hpp>

#include <cstdint>
#include <memory>
#include <string_view>

/// A zone from here to the end of the scope, named by a string literal: "area: what", such as "store: open".
#define EJ_PROFILE_ZONE(name) ZoneNamedN(TracyConcat(ej_profile_zone_, __LINE__), name, TracyIsStarted)

/// One frame of the window: Tracy's frame bar, and the unit its statistics are in.
#define EJ_PROFILE_FRAME()                                                                                             \
    do                                                                                                                 \
    {                                                                                                                  \
        if (TracyIsStarted)                                                                                            \
        {                                                                                                              \
            FrameMark;                                                                                                 \
        }                                                                                                              \
    } while (false)

/// A value over time (a string literal name and a number), such as the GPU time of a frame in milliseconds.
#define EJ_PROFILE_PLOT(name, value)                                                                                   \
    do                                                                                                                 \
    {                                                                                                                  \
        if (TracyIsStarted)                                                                                            \
        {                                                                                                              \
            TracyPlot(name, value);                                                                                    \
        }                                                                                                              \
    } while (false)

/// A message whose text is put together as the application runs, from its characters and their number: the name of a
/// screen. As with a zone, never what a person typed: no entry, note, name or setup.
#define EJ_PROFILE_MESSAGE_TEXT(text, size)                                                                            \
    do                                                                                                                 \
    {                                                                                                                  \
        if (TracyIsStarted)                                                                                            \
        {                                                                                                              \
            TracyMessage(text, size);                                                                                  \
        }                                                                                                              \
    } while (false)

/// A message on the timeline, from a string literal: an event with no duration, such as "app: came to the front".
#define EJ_PROFILE_MESSAGE(text)                                                                                       \
    do                                                                                                                 \
    {                                                                                                                  \
        if (TracyIsStarted)                                                                                            \
        {                                                                                                              \
            TracyMessageL(text);                                                                                       \
        }                                                                                                              \
    } while (false)

/// Names the calling thread on the timeline, from a string literal. Once for each thread, where it starts. A thread
/// that started before the profiler keeps the name the system has for it.
#define EJ_PROFILE_THREAD(name)                                                                                        \
    do                                                                                                                 \
    {                                                                                                                  \
        if (TracyIsStarted)                                                                                            \
        {                                                                                                              \
            tracy::SetThreadName(name);                                                                                \
        }                                                                                                              \
    } while (false)

namespace ej::profiling
{

/// A zone whose begin and end are in two functions, such as two signals of the window. Both must run on one thread.
/// Where one scope can hold the work, use EJ_PROFILE_ZONE.
class ZoneSpan
{
public:
    void begin(std::string_view name)
    {
        end();
        if (TracyIsStarted)
        {
            m_Zone = std::make_unique<tracy::ScopedZone>(std::uint32_t{0}, "", std::size_t{0}, "", std::size_t{0},
                                                         name.data(), name.size(), -1, true);
        }
    }

    void end()
    {
        m_Zone.reset();
    }

private:
    // Not a std::optional: GCC at -O3 warns that its value may be used uninitialized. It is allocated only while the
    // profiler runs.
    std::unique_ptr<tracy::ScopedZone> m_Zone;
};

} // namespace ej::profiling

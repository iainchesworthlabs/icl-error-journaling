// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

class QQuickWindow;

namespace ej::app
{

/// Gives Tracy the window's frames (docs/profiling.md, "Frames and the GPU"): a frame mark at each swap, and, on the
/// thread that renders, a zone and a plot for the synchronisation and the rendering of each frame, and a plot of the
/// GPU's time for the last frame that completed. Nothing is recorded while the profiler is not running. The GPU's time
/// needs the scene graph's timestamps, which main.cpp asks for (QSG_RHI_PROFILE) when the profiler starts with the
/// program. A profiler that is started later from the Developer page has the CPU's times, and the GPU's from the next
/// launch.
void profile_frames(QQuickWindow& window);

} // namespace ej::app

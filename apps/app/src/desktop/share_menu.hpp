// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "error_journaling/share.hpp"

#include <memory>

namespace ej::desktop
{

/// The share menu of the system, with "Copy the text" and "Save" of our own. Null where the system has none for a
/// desktop program (Windows and Linux), which use `ShareDesk`.
[[nodiscard]] std::unique_ptr<bridge::Share> make_share_menu();

} // namespace ej::desktop

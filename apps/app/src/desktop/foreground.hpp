// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

namespace ej::desktop
{

/// Gives the right to come to the front, which this new copy has because the person has just started it, to the copy
/// that is running. Windows makes a window flash in the task bar without it. Nothing is needed elsewhere.
void let_another_copy_come_forward();

} // namespace ej::desktop

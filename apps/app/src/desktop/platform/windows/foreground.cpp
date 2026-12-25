// SPDX-License-Identifier: GPL-3.0-or-later
#include "desktop/foreground.hpp"

#include <windows.h>

namespace ej::desktop
{

void let_another_copy_come_forward()
{
    // It fails when this copy has no such right itself, and then the running one flashes in the task bar.
    ::AllowSetForegroundWindow(ASFW_ANY);
}

} // namespace ej::desktop

// SPDX-License-Identifier: GPL-3.0-or-later
#include "desktop/session_end.hpp"

namespace ej::desktop
{

struct EndSignals::Handlers
{
};

EndSignals::EndSignals(std::function<void()> /*ended*/) {}
EndSignals::~EndSignals() = default;

} // namespace ej::desktop

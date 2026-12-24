// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "error_journaling/shortcuts.hpp"
#include "viewmodel/configuration_source.hpp"

namespace ej::viewmodel
{

/// Keeps the list of error types that the "Log an error" action offers (`bridge::Shortcuts`) the same as the setup: the
/// types in use, in the order of the list in Settings. It publishes once when it is made with a setup in force, and
/// after each change of the setup.
///
/// GUI thread only. The source and the shortcuts must outlive it.
class ShortcutTypes final : private ConfigurationObserver
{
public:
    ShortcutTypes(ConfigurationSource& configuration, bridge::Shortcuts& shortcuts);
    ~ShortcutTypes() override;

private:
    void on_configuration_changed(const ConfigurationSource& source) override;

    ConfigurationSource& m_Configuration;
    bridge::Shortcuts& m_Shortcuts;
};

} // namespace ej::viewmodel

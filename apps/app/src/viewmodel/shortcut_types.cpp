// SPDX-License-Identifier: GPL-3.0-or-later
#include "viewmodel/shortcut_types.hpp"

#include <vector>

namespace ej::viewmodel
{

ShortcutTypes::ShortcutTypes(ConfigurationSource& configuration, bridge::Shortcuts& shortcuts)
    : m_Configuration(configuration), m_Shortcuts(shortcuts)
{
    m_Configuration.add_observer(*this);
    if (m_Configuration.configured())
    {
        on_configuration_changed(m_Configuration);
    }
}

ShortcutTypes::~ShortcutTypes()
{
    m_Configuration.remove_observer(*this);
}

void ShortcutTypes::on_configuration_changed(const ConfigurationSource& source)
{
    std::vector<bridge::ShortcutErrorType> types;
    for (const ErrorType& type : source.configuration().m_ErrorTypes)
    {
        if (!type.m_Retired)
        {
            types.push_back({.m_Id = type.m_Id.format(), .m_Name = type.m_Name});
        }
    }
    m_Shortcuts.publish(types);
}

} // namespace ej::viewmodel

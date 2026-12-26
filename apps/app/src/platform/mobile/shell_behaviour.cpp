// SPDX-License-Identifier: GPL-3.0-or-later
#include "shell_behaviour.hpp"

namespace ej::app
{

namespace
{

/// The system runs one copy, decides the size of the window, and tells the application when it goes to the background
/// and comes back.
class MobileShellBehaviour final : public ShellBehaviour
{
public:
    std::optional<int> claim(const QString& /*folder*/, const QString& /*file*/) override
    {
        return std::nullopt;
    }
    [[nodiscard]] bool opened_files_are_copies() const override
    {
        return true;
    }
    [[nodiscard]] QString platform_name() const override
    {
        return QStringLiteral("ios");
    }
    void adapt(ej::bridge::PlatformServices& /*services*/) override {}
    QVariantMap window_properties(QObject& /*setup_files*/) override
    {
        return {};
    }
    void attach(QWindow& /*window*/, ShellActions /*actions*/) override {}
};

} // namespace

std::unique_ptr<ShellBehaviour> make_shell_behaviour()
{
    return std::make_unique<MobileShellBehaviour>();
}

} // namespace ej::app

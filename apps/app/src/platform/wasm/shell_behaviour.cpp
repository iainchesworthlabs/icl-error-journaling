// SPDX-License-Identifier: GPL-3.0-or-later
#include "shell_behaviour.hpp"

#include "viewmodel/whats_new_state.hpp"

#include <QCoreApplication>
#include <QDir>
#include <QFile>

namespace ej::app
{

namespace
{

/// The trial in a browser. The data folder is in memory and starts empty on each visit, so the application starts with
/// the made-up names and error types of the sample setup file, and not with the screens that ask for a setup.
class BrowserShellBehaviour final : public ShellBehaviour
{
public:
    std::optional<int> claim(const QString& folder, const QString& /*file*/) override
    {
        // Without the sample the application shows its first-launch screen, which works too.
        if (QDir().mkpath(folder))
        {
            QFile::copy(QStringLiteral(":/trial/sample-config.json"),
                        QDir(folder).filePath(QStringLiteral("configuration.json")));
        }
        // Every visit is a first visit: nobody has an earlier version to compare this one with.
        ej::viewmodel::WhatsNewState(QDir(folder).filePath(QStringLiteral("whats-new.ini")),
                                     QCoreApplication::applicationVersion())
            .markSeen();
        // The only style that is linked (packaging/browser.cmake).
        qputenv("QT_QUICK_CONTROLS_STYLE", "Basic");
        return std::nullopt;
    }
    [[nodiscard]] bool opened_files_are_copies() const override
    {
        return true;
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
    return std::make_unique<BrowserShellBehaviour>();
}

} // namespace ej::app

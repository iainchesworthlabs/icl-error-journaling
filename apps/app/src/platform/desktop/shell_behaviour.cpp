// SPDX-License-Identifier: GPL-3.0-or-later
#include "shell_behaviour.hpp"

#include "desktop/day_turn.hpp"
#include "desktop/menu_bar.hpp"
#include "desktop/running_copy.hpp"
#include "desktop/session_end.hpp"
#include "desktop/share_desk.hpp"
#include "desktop/share_menu.hpp"
#include "desktop/window_memory.hpp"
#include "error_journaling/platform_services.hpp"

#include <QDir>
#include <QFileInfo>
#include <QQmlEngine>
#include <QTextStream>
#include <cstdio>
#include <utility>

namespace ej::app
{

namespace
{

class DesktopShellBehaviour final : public ShellBehaviour
{
public:
    std::optional<int> claim(const QString& folder, const QString& file) override
    {
        m_Folder = folder;
        m_File = file.isEmpty() ? QString() : QFileInfo(file).absoluteFilePath();
        m_Copy = std::make_unique<desktop::RunningCopy>(folder);
        m_Copy->set_file(m_File);
        switch (m_Copy->claim())
        {
        case desktop::Claim::FIRST:
            break;
        case desktop::Claim::HANDED_OVER:
            return 0;
        case desktop::Claim::NO_ANSWER:
            QTextStream(stderr) << "Field Test is already running and does not answer.\n";
            return 1;
        }
        return std::nullopt;
    }

    [[nodiscard]] bool opened_files_are_copies() const override
    {
        return false;
    }

    [[nodiscard]] QString platform_name() const override
    {
        return QStringLiteral("desktop");
    }

    void adapt(ej::bridge::PlatformServices& services) override
    {
        services.m_Share = desktop::make_share_menu();
        if (services.m_Share)
        {
            return;
        }
        auto desk = std::make_unique<desktop::ShareDesk>();
        m_ShareDesk = desk.get();
        services.m_Share = std::move(desk);
    }

    QVariantMap window_properties(QObject& setup_files) override
    {
        m_Memory = std::make_unique<desktop::WindowMemory>(QDir(m_Folder).filePath(QStringLiteral("window-state.ini")));
        QVariantMap properties = m_Memory->properties();
        properties.insert(QStringLiteral("openedFiles"), QVariant::fromValue(&setup_files));
        properties.insert(QStringLiteral("computer"), true);
        properties.insert(QStringLiteral("menuBarWanted"), desktop::has_menu_bar());
        if (m_ShareDesk != nullptr)
        {
            QQmlEngine::setObjectOwnership(m_ShareDesk, QQmlEngine::CppOwnership);
            properties.insert(QStringLiteral("shareDesk"), QVariant::fromValue(m_ShareDesk));
        }
        return properties;
    }

    void attach(QWindow& window, ShellActions actions) override
    {
        QObject::connect(m_Copy.get(), &desktop::RunningCopy::requested, m_Copy.get(),
                         [open_file = actions.open_file](const QString& file)
                         {
                             if (!file.isEmpty())
                             {
                                 open_file(file);
                             }
                         });
        if (!m_File.isEmpty())
        {
            actions.open_file(m_File);
        }
        m_Copy->listen(window);
        if (m_Memory)
        {
            m_Memory->follow(window);
        }
        m_DayTurn = std::make_unique<desktop::DayTurn>(std::move(actions.today), std::move(actions.check_day));
        m_SessionEnd = std::make_unique<desktop::SessionEnd>(std::move(actions.flush));
    }

private:
    QString m_Folder;
    QString m_File;
    desktop::ShareDesk* m_ShareDesk = nullptr; // owned by the bridge, which outlives the window; null on a Mac
    std::unique_ptr<desktop::RunningCopy> m_Copy;
    std::unique_ptr<desktop::WindowMemory> m_Memory;
    std::unique_ptr<desktop::DayTurn> m_DayTurn;
    std::unique_ptr<desktop::SessionEnd> m_SessionEnd;
};

} // namespace

std::unique_ptr<ShellBehaviour> make_shell_behaviour()
{
    return std::make_unique<DesktopShellBehaviour>();
}

} // namespace ej::app

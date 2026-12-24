// SPDX-License-Identifier: GPL-3.0-or-later
#include "shell_behaviour.hpp"

#include "desktop/day_turn.hpp"
#include "desktop/running_copy.hpp"
#include "desktop/session_end.hpp"
#include "desktop/window_memory.hpp"

#include <QDir>
#include <QTextStream>
#include <cstdio>

namespace ej::app
{

namespace
{

class DesktopShellBehaviour final : public ShellBehaviour
{
public:
    std::optional<int> claim(const QString& folder) override
    {
        m_Folder = folder;
        m_Copy = std::make_unique<desktop::RunningCopy>(folder);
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

    QVariantMap window_properties() override
    {
        m_Memory = std::make_unique<desktop::WindowMemory>(QDir(m_Folder).filePath(QStringLiteral("window-state.ini")));
        return m_Memory->properties();
    }

    void attach(QWindow& window, ShellActions actions) override
    {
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

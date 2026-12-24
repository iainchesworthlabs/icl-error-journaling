// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <QDate>
#include <QString>
#include <QVariantMap>
#include <functional>
#include <memory>
#include <optional>

class QWindow;

namespace ej::app
{

/// What the behaviour asks of the application. All are called on the GUI thread.
struct ShellActions
{
    /// Writes the note draft and finishes the writes in flight.
    std::function<void()> flush;
    /// The day check (`DayWatcher::check`).
    std::function<void()> check_day;
    /// The date in the zone the device is in now; an invalid date when it cannot be worked out.
    std::function<QDate()> today;
};

/// What an application has to do itself on a computer and what a phone does for it: one running copy, the end of the
/// session, a window that stays open at midnight, and the place of the window. The files of `src/platform/desktop/` and
/// `src/platform/mobile/` each define `make_shell_behaviour`, and the build compiles one of them.
class ShellBehaviour
{
public:
    ShellBehaviour() = default;
    ShellBehaviour(const ShellBehaviour&) = delete;
    ShellBehaviour& operator=(const ShellBehaviour&) = delete;
    virtual ~ShellBehaviour() = default;

    /// Before anything reads or writes the data in `folder`. An exit code when another copy has the folder, which has
    /// been asked to come to the front: this one must end. Needs a QCoreApplication, and no window system.
    [[nodiscard]] virtual std::optional<int> claim(const QString& folder) = 0;

    /// Whether a file that the system opens in the application is a copy made for it, as on a phone, or the person's
    /// own.
    [[nodiscard]] virtual bool opened_files_are_copies() const = 0;

    /// The initial properties of the window: the place it had last time. Empty for the window's own size.
    [[nodiscard]] virtual QVariantMap window_properties() = 0;

    /// The window is there. Called once.
    virtual void attach(QWindow& window, ShellActions actions) = 0;
};

[[nodiscard]] std::unique_ptr<ShellBehaviour> make_shell_behaviour();

} // namespace ej::app

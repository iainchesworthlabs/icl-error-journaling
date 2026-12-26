// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <QDate>
#include <QString>
#include <QVariantMap>
#include <functional>
#include <memory>
#include <optional>

class QObject;
class QWindow;

namespace ej::bridge
{
struct PlatformServices;
}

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
    /// Offers a setup file for import, given its full path.
    std::function<void(const QString&)> open_file;
};

/// What an application has to do itself on a computer and what a phone does for it: one running copy, the end of the
/// session, a window that stays open at midnight, and the place of the window. The files of `src/platform/desktop/`,
/// `src/platform/mobile/` and `src/platform/wasm/` each define `make_shell_behaviour`, and the build compiles one of
/// them.
class ShellBehaviour
{
public:
    ShellBehaviour() = default;
    ShellBehaviour(const ShellBehaviour&) = delete;
    ShellBehaviour& operator=(const ShellBehaviour&) = delete;
    virtual ~ShellBehaviour() = default;

    /// Before anything reads or writes the data in `folder`. An exit code when another copy has the folder, which has
    /// been asked to come to the front and to open `file`: this one must end. `file` is the setup file that the
    /// application was started with, or empty. Needs a QCoreApplication, and no window system.
    [[nodiscard]] virtual std::optional<int> claim(const QString& folder, const QString& file) = 0;

    /// Whether a file that the system opens in the application is a copy made for it, as on a phone, or the person's
    /// own.
    [[nodiscard]] virtual bool opened_files_are_copies() const = 0;

    /// The kind of system, as the About page shows it.
    [[nodiscard]] virtual QString platform_name() const = 0;

    /// Before anything uses the services of the platform: replaces the ones that this system has an own version of.
    virtual void adapt(ej::bridge::PlatformServices& services) = 0;

    /// The initial properties of the window: the place it had last time, and where the shell gets the setup files that
    /// the system opens. `setup_files` is the `SetupFiles`, which the phone's file chooser listens to itself.
    [[nodiscard]] virtual QVariantMap window_properties(QObject& setup_files) = 0;

    /// The window is there. Called once.
    virtual void attach(QWindow& window, ShellActions actions) = 0;
};

[[nodiscard]] std::unique_ptr<ShellBehaviour> make_shell_behaviour();

} // namespace ej::app

// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "error_journaling/build_channel.hpp"

#include <QObject>
#include <QString>
#include <QStringList>
#include <chrono>
#include <functional>
#include <optional>

namespace ej::viewmodel
{

/// "debug", "testflight", "app_store" or "release".
[[nodiscard]] QString channel_key(bridge::BuildChannel channel);

/// Whether the profiler starts with the application when nobody has chosen: in a Debug and a TestFlight build only.
[[nodiscard]] bool profiling_by_default(bridge::BuildChannel channel);

/// How long a launch waits for Tracy to connect when the Developer page asked it to: long enough to press Connect on
/// the computer, well inside the time iOS gives a launch before it ends the program.
inline constexpr std::chrono::seconds LAUNCH_WAIT{10};

/// The switches of the Developer page, kept in a small file of their own beside the data, outside the store. They are
/// read before the window is made, so that a launch can be profiled. An empty path keeps nothing.
class DeveloperSettings
{
public:
    explicit DeveloperSettings(QString path = {});

    /// The choice of the Profiling switch, or nothing when nobody has chosen.
    [[nodiscard]] std::optional<bool> profiling() const;
    /// Keeps the choice; nothing forgets it.
    void set_profiling(std::optional<bool> choice) const;

    /// Whether the next launch waits for Tracy.
    [[nodiscard]] bool launch_wait() const;
    void set_launch_wait(bool on) const;
    /// Reads it and removes it: it is for one launch, so a launch that ends badly does not leave every later one
    /// waiting.
    [[nodiscard]] bool take_launch_wait() const;

private:
    QString m_Path;
};

/// The profiler as the Developer page and the launch see it. Tests give one that opens no port.
struct Profiler
{
    std::function<bool()> available;
    std::function<void()> start;
    std::function<bool()> started;
    std::function<bool()> connected;
    std::function<bool(std::chrono::milliseconds)> wait_for_connection;
    std::function<void()> listen_again;
    /// The addresses of this device for a computer on the same network.
    std::function<QStringList()> addresses;
};

/// The program's own profiler (ej::profiling).
[[nodiscard]] Profiler program_profiler();

/// Starts the profiler where it is wanted, and says whether it runs: by itself in a Debug or a TestFlight build, or
/// where the switch was turned on. "Wait for Tracy" starts it for this launch whatever the switch says, and waits for
/// Tracy to connect, because nothing before the connection is recorded.
bool start_profiler_at_launch(const Profiler& profiler, bridge::BuildChannel channel,
                              const DeveloperSettings& settings);

/// What the Developer page shows: the switch that starts Tracy's profiler, what the profiler is doing, and the switch
/// that has the next launch wait for Tracy to connect.
class DeveloperModel : public QObject
{
    Q_OBJECT
    /// channel_key() of this copy of the program.
    Q_PROPERTY(QString channel READ channel CONSTANT FINAL)
    /// Whether About lists the page without being asked: in a Debug and a TestFlight build. In the others it waits
    /// for the taps on the version.
    Q_PROPERTY(bool listed READ listed CONSTANT FINAL)
    /// Whether this build has Tracy's client.
    Q_PROPERTY(bool profilingAvailable READ profilingAvailable CONSTANT FINAL)
    /// Whether the profiler starts with the application, as chosen or by the channel's default.
    Q_PROPERTY(bool profilingOn READ profilingOn WRITE setProfilingOn NOTIFY changed FINAL)
    /// "off", "listening", "connected" (to Tracy on a computer) or "stopping" (switched off, and running until the
    /// application is closed).
    Q_PROPERTY(QString profilingStatus READ profilingStatus NOTIFY changed FINAL)
    /// The addresses to give Tracy on a computer on the same network, while the profiler runs. Empty when it does not,
    /// or when the device is on no network.
    Q_PROPERTY(QStringList addresses READ addresses NOTIFY changed FINAL)
    /// Whether the next launch starts the profiler and waits up to LAUNCH_WAIT for Tracy. Once, then it is off again.
    Q_PROPERTY(bool waitNextLaunch READ waitNextLaunch WRITE setWaitNextLaunch NOTIFY changed FINAL)
    /// The name of the screen that shows, such as "log" or "settings". A message on Tracy's timeline says each one,
    /// so that a recording tells what the person was doing.
    Q_PROPERTY(QString screen READ screen WRITE setScreen NOTIFY screenChanged FINAL)
    /// LAUNCH_WAIT in seconds.
    Q_PROPERTY(int launchWaitSeconds READ launchWaitSeconds CONSTANT FINAL)

public:
    /// `settings` is where the switches are kept. Tests give a `profiler` that opens no port.
    DeveloperModel(bridge::BuildChannel channel, DeveloperSettings settings, Profiler profiler = program_profiler(),
                   QObject* parent = nullptr);

    [[nodiscard]] QString channel() const;
    [[nodiscard]] bool listed() const;
    [[nodiscard]] bool profilingAvailable() const;
    [[nodiscard]] bool profilingOn() const;
    /// On starts the profiler now as well as at every launch. Off takes effect at the next launch: Tracy cannot stop
    /// while the program runs.
    void setProfilingOn(bool on);
    [[nodiscard]] QString profilingStatus() const;
    [[nodiscard]] QStringList addresses() const;
    [[nodiscard]] bool waitNextLaunch() const;
    /// It starts nothing now.
    void setWaitNextLaunch(bool on);
    /// Whether the application is in front. Coming back opens the profiler's port again, which iOS takes from a program
    /// that it suspends. main.cpp calls it.
    void set_application_active(bool active);
    [[nodiscard]] QString screen() const
    {
        return m_Screen;
    }
    void setScreen(const QString& name);
    [[nodiscard]] static int launchWaitSeconds() noexcept;

    /// Looks at the profiler again. The page asks every second while it shows, because Tracy says nothing when a
    /// computer connects, and the device may join another network.
    Q_INVOKABLE void refresh();

signals:
    void changed();
    void screenChanged();

private:
    Profiler m_Profiler;
    bridge::BuildChannel m_Channel;
    DeveloperSettings m_Settings;
    QString m_SeenStatus;
    QStringList m_SeenAddresses;
    bool m_Active = true;
    QString m_Screen;
};

} // namespace ej::viewmodel

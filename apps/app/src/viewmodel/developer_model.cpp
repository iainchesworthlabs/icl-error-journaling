// SPDX-License-Identifier: GPL-3.0-or-later
#include "viewmodel/developer_model.hpp"

#include "error_journaling/build_channel.hpp"
#include "error_journaling/profiling/control.hpp"
#include "error_journaling/profiling/zones.hpp"

#include <QByteArray>
#include <QSettings>
#include <QString>
#include <QStringList>
#include <cstddef>
#include <optional>
#include <string>
#include <utility>

namespace ej::viewmodel
{

namespace
{

using bridge::BuildChannel;

const QString PROFILING_KEY = QStringLiteral("developer/profiling");
const QString LAUNCH_WAIT_KEY = QStringLiteral("developer/wait-next-launch");
const QString ON = QStringLiteral("on");
const QString OFF = QStringLiteral("off");

/// profiling::addresses() as QML takes them.
QStringList profiler_addresses()
{
    QStringList found;
    for (const std::string& address : profiling::addresses())
    {
        found.push_back(QString::fromStdString(address));
    }
    return found;
}

} // namespace

QString channel_key(BuildChannel channel)
{
    switch (channel)
    {
    case BuildChannel::DEBUG:
        return QStringLiteral("debug");
    case BuildChannel::TESTFLIGHT:
        return QStringLiteral("testflight");
    case BuildChannel::APP_STORE:
        return QStringLiteral("app_store");
    case BuildChannel::RELEASE:
        break;
    }
    return QStringLiteral("release");
}

bool profiling_by_default(BuildChannel channel)
{
    return channel == BuildChannel::DEBUG || channel == BuildChannel::TESTFLIGHT;
}

DeveloperSettings::DeveloperSettings(QString path) : m_Path(std::move(path)) {}

std::optional<bool> DeveloperSettings::profiling() const
{
    if (m_Path.isEmpty())
    {
        return std::nullopt;
    }
    const QString value = QSettings(m_Path, QSettings::IniFormat).value(PROFILING_KEY).toString();
    if (value == ON)
    {
        return true;
    }
    if (value == OFF)
    {
        return false;
    }
    return std::nullopt;
}

void DeveloperSettings::set_profiling(std::optional<bool> choice) const
{
    if (m_Path.isEmpty())
    {
        return;
    }
    QSettings settings(m_Path, QSettings::IniFormat);
    if (choice)
    {
        settings.setValue(PROFILING_KEY, *choice ? ON : OFF);
    }
    else
    {
        settings.remove(PROFILING_KEY);
    }
}

bool DeveloperSettings::launch_wait() const
{
    return !m_Path.isEmpty() && QSettings(m_Path, QSettings::IniFormat).value(LAUNCH_WAIT_KEY).toString() == ON;
}

void DeveloperSettings::set_launch_wait(bool on) const
{
    if (m_Path.isEmpty())
    {
        return;
    }
    QSettings settings(m_Path, QSettings::IniFormat);
    if (on)
    {
        settings.setValue(LAUNCH_WAIT_KEY, ON);
    }
    else
    {
        settings.remove(LAUNCH_WAIT_KEY);
    }
}

bool DeveloperSettings::take_launch_wait() const
{
    const bool on = launch_wait();
    if (on)
    {
        set_launch_wait(false);
    }
    return on;
}

Profiler program_profiler()
{
    return {&profiling::available,           &profiling::start,        &profiling::started, &profiling::connected,
            &profiling::wait_for_connection, &profiling::listen_again, &profiler_addresses};
}

bool start_profiler_at_launch(const Profiler& profiler, BuildChannel channel, const DeveloperSettings& settings)
{
    const bool wait = settings.take_launch_wait();
    if (!wait && !settings.profiling().value_or(profiling_by_default(channel)))
    {
        return false;
    }
    profiler.start();
    if (wait)
    {
        profiler.wait_for_connection(LAUNCH_WAIT);
    }
    return profiler.started();
}

DeveloperModel::DeveloperModel(BuildChannel channel, DeveloperSettings settings, Profiler profiler, QObject* parent)
    : QObject(parent), m_Profiler(std::move(profiler)), m_Channel(channel), m_Settings(std::move(settings))
{
}

QString DeveloperModel::channel() const
{
    return channel_key(m_Channel);
}

bool DeveloperModel::listed() const
{
    return profiling_by_default(m_Channel);
}

bool DeveloperModel::profilingAvailable() const
{
    return m_Profiler.available();
}

bool DeveloperModel::profilingOn() const
{
    return profilingAvailable() && m_Settings.profiling().value_or(profiling_by_default(m_Channel));
}

void DeveloperModel::setProfilingOn(bool on)
{
    if (!profilingAvailable())
    {
        return;
    }
    // The default is not kept as a choice, so it follows the channel: a TestFlight copy that is replaced by the App
    // Store's stops profiling.
    const bool is_default = on == profiling_by_default(m_Channel);
    m_Settings.set_profiling(is_default ? std::nullopt : std::optional<bool>(on));
    if (on)
    {
        m_Profiler.start();
    }
    emit changed();
}

QString DeveloperModel::profilingStatus() const
{
    if (!m_Profiler.started())
    {
        return QStringLiteral("off");
    }
    if (!profilingOn())
    {
        return QStringLiteral("stopping");
    }
    return m_Profiler.connected() ? QStringLiteral("connected") : QStringLiteral("listening");
}

QStringList DeveloperModel::addresses() const
{
    return m_Profiler.started() ? m_Profiler.addresses() : QStringList();
}

bool DeveloperModel::waitNextLaunch() const
{
    return profilingAvailable() && m_Settings.launch_wait();
}

void DeveloperModel::setWaitNextLaunch(bool on)
{
    if (!profilingAvailable())
    {
        return;
    }
    m_Settings.set_launch_wait(on);
    emit changed();
}

void DeveloperModel::set_application_active(bool active)
{
    if (active == m_Active)
    {
        return;
    }
    m_Active = active;
    if (!active)
    {
        EJ_PROFILE_MESSAGE("app: put away");
        return;
    }
    EJ_PROFILE_MESSAGE("app: came back");
    if (m_Profiler.started())
    {
        m_Profiler.listen_again();
    }
}

void DeveloperModel::setScreen(const QString& name)
{
    if (name == m_Screen)
    {
        return;
    }
    m_Screen = name;
    const QByteArray text = "screen: " + name.toUtf8();
    EJ_PROFILE_MESSAGE_TEXT(text.constData(), static_cast<std::size_t>(text.size()));
    emit screenChanged();
}

int DeveloperModel::launchWaitSeconds() noexcept
{
    return static_cast<int>(LAUNCH_WAIT.count());
}

void DeveloperModel::refresh()
{
    const QString status = profilingStatus();
    const QStringList found = addresses();
    if (status != m_SeenStatus || found != m_SeenAddresses)
    {
        m_SeenStatus = status;
        m_SeenAddresses = found;
        emit changed();
    }
}

} // namespace ej::viewmodel

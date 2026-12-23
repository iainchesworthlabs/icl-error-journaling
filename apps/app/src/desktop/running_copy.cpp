// SPDX-License-Identifier: GPL-3.0-or-later
#include "desktop/running_copy.hpp"

#include "desktop/foreground.hpp"

#include <QDir>
#include <QElapsedTimer>
#include <QFile>
#include <QSaveFile>
#include <QThread>
#include <filesystem>
#include <utility>

namespace ej::desktop
{

namespace
{
// Wayland lets a program come to the front only with a token from the program the person used last. The launcher gives
// one to the new copy, in this variable, and Qt uses the one it finds there when a window asks to be activated.
constexpr const char* ACTIVATION_TOKEN = "XDG_ACTIVATION_TOKEN";
constexpr unsigned long POLL_MS = 50;
constexpr qint64 LONGEST_TOKEN = 4096;
} // namespace

RunningCopy::RunningCopy(QString folder, QObject* parent) : QObject(parent), m_Folder(std::move(folder)) {}

QString RunningCopy::requests_folder() const
{
    return QDir(m_Folder).filePath(QStringLiteral("requests"));
}

QString RunningCopy::request_file() const
{
    return QDir(requests_folder()).filePath(QStringLiteral("come-forward"));
}

Claim RunningCopy::claim(std::chrono::milliseconds patience)
{
    const StorageLocation location(std::filesystem::path(m_Folder.toStdU16String()));
    const auto take = [this, &location]
    {
        auto lock = StoreLock::take(location);
        if (lock)
        {
            m_Lock.emplace(std::move(*lock));
        }
        return lock || lock.error().m_Kind != StorageErrorKind::LOCKED;
    };
    if (take())
    {
        return Claim::FIRST;
    }

    let_another_copy_come_forward();
    QDir().mkpath(requests_folder());
    QSaveFile request(request_file());
    const bool asked =
        request.open(QIODevice::WriteOnly) && request.write(qgetenv(ACTIVATION_TOKEN)) >= 0 && request.commit();

    QElapsedTimer waited;
    waited.start();
    do
    {
        if (asked && !QFile::exists(request_file()))
        {
            return Claim::HANDED_OVER;
        }
        QThread::msleep(POLL_MS);
        if (take())
        {
            QFile::remove(request_file());
            return Claim::FIRST;
        }
    } while (!waited.hasExpired(patience.count()));
    QFile::remove(request_file());
    return Claim::NO_ANSWER;
}

void RunningCopy::listen(QWindow& window)
{
    m_Window = &window;
    QDir().mkpath(requests_folder());
    m_Watcher = std::make_unique<QFileSystemWatcher>();
    connect(m_Watcher.get(), &QFileSystemWatcher::directoryChanged, this, &RunningCopy::take_request);
    m_Watcher->addPath(requests_folder());
    // One that came while the application was starting.
    take_request();
}

void RunningCopy::take_request()
{
    QFile request(request_file());
    if (!request.open(QIODevice::ReadOnly))
    {
        return;
    }
    const QByteArray token = request.read(LONGEST_TOKEN);
    request.close();
    if (!request.remove())
    {
        return;
    }
    if (m_Window != nullptr)
    {
        if (!token.isEmpty())
        {
            qputenv(ACTIVATION_TOKEN, token);
        }
        m_Window->setWindowStates(m_Window->windowStates() & ~Qt::WindowMinimized);
        m_Window->raise();
        m_Window->requestActivate();
    }
    emit requested();
}

} // namespace ej::desktop

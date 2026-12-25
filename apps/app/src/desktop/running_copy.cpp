// SPDX-License-Identifier: GPL-3.0-or-later
#include "desktop/running_copy.hpp"

#include "desktop/foreground.hpp"

#include <QDir>
#include <QElapsedTimer>
#include <QFile>
#include <QFileInfo>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSaveFile>
#include <QThread>
#include <QUuid>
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
// Far more than a path and a token need.
constexpr qint64 LONGEST_REQUEST = 65536;
const QString KEY_FILE = QStringLiteral("file");
const QString KEY_TOKEN = QStringLiteral("activation_token");
} // namespace

RunningCopy::RunningCopy(QString folder, QObject* parent) : QObject(parent), m_Folder(std::move(folder)) {}

QString RunningCopy::requests_folder() const
{
    return QDir(m_Folder).filePath(QStringLiteral("requests"));
}

void RunningCopy::set_file(const QString& path)
{
    // The running copy has a working folder of its own.
    m_File = path.isEmpty() ? QString() : QFileInfo(path).absoluteFilePath();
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
    const QString request_file =
        QDir(requests_folder()).filePath(QUuid::createUuid().toString(QUuid::WithoutBraces) + QStringLiteral(".json"));
    const QByteArray content =
        QJsonDocument(QJsonObject{{KEY_FILE, m_File}, {KEY_TOKEN, qEnvironmentVariable(ACTIVATION_TOKEN)}})
            .toJson(QJsonDocument::Compact);
    QSaveFile request(request_file);
    const bool asked =
        request.open(QIODevice::WriteOnly) && request.write(content) == content.size() && request.commit();

    QElapsedTimer waited;
    waited.start();
    do
    {
        if (asked && !QFile::exists(request_file))
        {
            return Claim::HANDED_OVER;
        }
        QThread::msleep(POLL_MS);
        if (take())
        {
            QFile::remove(request_file);
            return Claim::FIRST;
        }
    } while (!waited.hasExpired(patience.count()));
    QFile::remove(request_file);
    return Claim::NO_ANSWER;
}

void RunningCopy::listen(QWindow& window)
{
    m_Window = &window;
    QDir().mkpath(requests_folder());
    m_Watcher = std::make_unique<QFileSystemWatcher>();
    connect(m_Watcher.get(), &QFileSystemWatcher::directoryChanged, this, &RunningCopy::take_requests);
    m_Watcher->addPath(requests_folder());
    // Those that came while the application was starting.
    take_requests();
}

void RunningCopy::take_requests()
{
    const QDir folder(requests_folder());
    for (const QString& name : folder.entryList({QStringLiteral("*.json")}, QDir::Files, QDir::Time | QDir::Reversed))
    {
        take(folder.filePath(name));
    }
}

void RunningCopy::take(const QString& request_file)
{
    QFile request(request_file);
    if (!request.open(QIODevice::ReadOnly))
    {
        return;
    }
    const QJsonObject content = QJsonDocument::fromJson(request.read(LONGEST_REQUEST)).object();
    request.close();
    // The later copy ends when the file has gone, so a request that stays was not taken.
    if (!request.remove())
    {
        return;
    }
    if (m_Window != nullptr)
    {
        if (const QString token = content.value(KEY_TOKEN).toString(); !token.isEmpty())
        {
            qputenv(ACTIVATION_TOKEN, token.toUtf8());
        }
        m_Window->setWindowStates(m_Window->windowStates() & ~Qt::WindowMinimized);
        m_Window->raise();
        m_Window->requestActivate();
    }
    emit requested(content.value(KEY_FILE).toString());
}

} // namespace ej::desktop

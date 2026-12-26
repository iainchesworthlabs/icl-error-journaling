// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "error_journaling/store_lock.hpp"

#include <QFileSystemWatcher>
#include <QObject>
#include <QPointer>
#include <QString>
#include <QTimer>
#include <QWindow>
#include <chrono>
#include <memory>
#include <optional>

namespace ej::desktop
{

enum class Claim
{
    FIRST,       ///< This copy has the data, or no copy can have it and the store will say why.
    HANDED_OVER, ///< Another copy has it and has taken the request to come to the front.
    NO_ANSWER,   ///< Another copy has it and has not answered in time.
};

/// One running copy for each data folder. The copy that holds the store's lock is the one that runs. A later copy
/// leaves a request in the folder `requests/`, waits until it has been taken, and ends; the running copy watches the
/// folder, brings its window to the front, and opens the file that the later copy was started with. Each request is a
/// file of its own, because a person who opens two setup files at once starts two copies.
///
/// Files are used because the application has no network code, and Qt's local sockets are part of Qt Network.
class RunningCopy : public QObject
{
    Q_OBJECT

public:
    explicit RunningCopy(QString folder, QObject* parent = nullptr);

    /// Takes the data folder or hands over to the copy that has it. Waits for `patience` at most, which covers a copy
    /// that is just ending (this one then takes its place) and one that is still starting.
    [[nodiscard]] Claim claim(std::chrono::milliseconds patience = std::chrono::seconds(5));

    /// The setup file that this copy was started with, for the copy that is running. Before `claim`.
    void set_file(const QString& path);

    /// The first copy only: brings `window` to the front on each request from now on.
    void listen(QWindow& window);

signals:
    /// A request was taken, after the window was asked to come to the front. `file` is the full path of the file to
    /// open; empty when the later copy was started without one.
    void requested(const QString& file);

private:
    [[nodiscard]] QString requests_folder() const;
    void take_requests();
    /// False when the request is still there, because another program has it open.
    [[nodiscard]] bool take(const QString& request_file);

    QString m_Folder;
    QString m_File;
    std::optional<StoreLock> m_Lock;
    // Made when it is first needed: `claim` can run before the application object that the watcher works with.
    std::unique_ptr<QFileSystemWatcher> m_Watcher;
    QPointer<QWindow> m_Window;
    // Looks again for a request that could not be taken: the folder does not change when the other program closes it.
    QTimer m_Retry;
    int m_RetriesLeft = 0;
};

} // namespace ej::desktop

// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <QObject>
#include <QString>
#include <QStringList>

class QUrl;

namespace ej::bridge
{

/// The errors that something outside the application asked it to log: the "Log an error" action (Shortcuts, Action
/// Button) and the Lock Screen widget. They wait here until the shell can log them, because a request can start the
/// application, or come while the new-day question is on screen. The shell logs each one as a tile does.
///
/// A request is the id or the name of an error type, as text: the action has the id, and the widget has the name that
/// was typed in its settings. `SettingsModel::errorTypeFor` finds the type.
class LogRequests : public QObject
{
    Q_OBJECT
    /// The oldest request, or an empty string when none waits.
    Q_PROPERTY(QString next READ next NOTIFY changed)

public:
    /// More requests than this are dropped: nobody waits for that many.
    static constexpr int MAX_WAITING = 20;
    /// The address that the widget opens: fieldtest://log?type=<name>. The scheme is not in Info.plist, so the system
    /// gives it to the application from its own widget only, and no other application and no web page can log an error.
    static constexpr const char* URL_SCHEME = "fieldtest";
    static constexpr const char* URL_HOST = "log";
    static constexpr const char* URL_TYPE_KEY = "type";

    using QObject::QObject;

    [[nodiscard]] QString next() const;

    /// A blank request is ignored.
    void request(const QString& type);

    /// Takes the oldest request off the list and returns it; empty when none waits.
    Q_INVOKABLE QString take();

public slots:
    /// `QDesktopServices::setUrlHandler` calls it. An address of another form is ignored.
    void openUrl(const QUrl& url);

signals:
    void changed();
    /// A request was added.
    void arrived();

private:
    QStringList m_Waiting;
};

} // namespace ej::bridge

// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

// Which version's What's New the person has seen, so that the app shows the sheet once after an update.
//
// The version seen last is kept in a small file beside the data, like HelpState: it is a setting of the application,
// and nothing in it reaches the store, the journals or a setup file. The versions up to 1.0.1 wrote no such file, so
// without one the person is taken to come from 1.0.1: the notes of 1.1 are new and those of 1.0 are not. A new install
// has no file either: the shell calls `markSeen()` when the first-launch screen shows, because nothing is new to a
// person who has not used the app. A file that cannot be read, or that holds something that is not a version, is
// treated as absent.

#include <QObject>
#include <QString>
#include <QVersionNumber>

namespace ej::viewmodel
{

class WhatsNewState final : public QObject
{
    Q_OBJECT

public:
    /// `file` is the path of the settings file (created on the first write); empty keeps nothing. `version` is the
    /// version of this app, such as "1.1.0".
    WhatsNewState(QString file, const QString& version, QObject* parent = nullptr);

    /// Whether this app is `version` or later. The notes of a version that is not out yet are not shown.
    Q_INVOKABLE [[nodiscard]] bool includes(const QString& version) const;

    /// Whether `version` came after the one seen last, and this app includes it.
    Q_INVOKABLE [[nodiscard]] bool isNew(const QString& version) const;

    /// The person has seen the notes of this app's version. An older app never lowers the version seen.
    Q_INVOKABLE void markSeen();

private:
    QString m_File;
    QVersionNumber m_Version;
    QVersionNumber m_Seen;
};

} // namespace ej::viewmodel

// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <QObject>
#include <functional>
#include <memory>

namespace ej::desktop
{

/// Turns the signals that ask a program to end (SIGTERM, SIGINT, SIGHUP) into `ended` on the thread that made this
/// object, while the object lives. A Linux session ends its programs with SIGTERM. Windows has no such signals, and
/// there this does nothing. One object at a time.
class EndSignals
{
public:
    explicit EndSignals(std::function<void()> ended);
    ~EndSignals();

    EndSignals(const EndSignals&) = delete;
    EndSignals& operator=(const EndSignals&) = delete;

private:
    struct Handlers;
    std::unique_ptr<Handlers> m_Handlers;
};

/// Keeps what the person typed when the session ends. Every entry is on the disk already; the draft of a note is
/// written a moment after the last key. `flush` runs when the system says that the session is ending (Windows, the Mac
/// and a Linux session manager do), and a signal to end quits the application in the usual way, which also flushes.
class SessionEnd : public QObject
{
    Q_OBJECT

public:
    explicit SessionEnd(std::function<void()> flush, QObject* parent = nullptr);

private:
    std::function<void()> m_Flush;
    EndSignals m_Signals;
};

} // namespace ej::desktop

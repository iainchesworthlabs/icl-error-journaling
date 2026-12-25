// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <QDate>
#include <QElapsedTimer>
#include <QObject>
#include <QTimer>
#include <chrono>
#include <functional>

namespace ej::desktop
{

/// Calls `turned` when the date changes while the application is open: at midnight, after the computer was asleep, and
/// when the time zone or the clock is changed. A phone sends the application to the background and back, which is when
/// it checks the day; a window on a computer can stay in front for days.
///
/// It looks at the date once a minute, and not once at midnight, because a timer does not count the time asleep on
/// every system. It calls once for each new date, so a prompt that the person has closed does not come back.
///
/// It waits while the person is typing: the new-day prompt takes the focus, and a space or a return meant for a note
/// would press its first button.
class DayTurn : public QObject
{
    Q_OBJECT

public:
    /// `today` can give an invalid date, which is ignored.
    /// `quiet` is how long the keyboard must have been still.
    DayTurn(std::function<QDate()> today, std::function<void()> turned,
            std::chrono::milliseconds interval = std::chrono::minutes(1),
            std::chrono::milliseconds quiet = std::chrono::seconds(10), QObject* parent = nullptr);

protected:
    bool eventFilter(QObject* watched, QEvent* event) override;

private:
    void look();

    std::function<QDate()> m_Today;
    std::function<void()> m_Turned;
    std::chrono::milliseconds m_Quiet;
    QElapsedTimer m_SinceKey; // Not valid before the first key.
    QDate m_Last;
    QTimer m_Timer;
};

} // namespace ej::desktop

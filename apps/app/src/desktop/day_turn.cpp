// SPDX-License-Identifier: GPL-3.0-or-later
#include "desktop/day_turn.hpp"

#include <QCoreApplication>
#include <QEvent>
#include <utility>

namespace ej::desktop
{

DayTurn::DayTurn(std::function<QDate()> today, std::function<void()> turned, std::chrono::milliseconds interval,
                 std::chrono::milliseconds quiet, QObject* parent)
    : QObject(parent), m_Today(std::move(today)), m_Turned(std::move(turned)), m_Quiet(quiet), m_Last(m_Today())
{
    QCoreApplication::instance()->installEventFilter(this);
    connect(&m_Timer, &QTimer::timeout, this, &DayTurn::look);
    m_Timer.start(interval);
}

bool DayTurn::eventFilter(QObject* watched, QEvent* event)
{
    if (event->type() == QEvent::KeyPress || event->type() == QEvent::InputMethod)
    {
        m_SinceKey.start();
    }
    return QObject::eventFilter(watched, event);
}

void DayTurn::look()
{
    const QDate today = m_Today();
    if (!today.isValid() || today == m_Last)
    {
        return;
    }
    if (m_SinceKey.isValid() && !m_SinceKey.hasExpired(m_Quiet.count()))
    {
        return; // The next look asks again.
    }
    m_Last = today;
    m_Turned();
}

} // namespace ej::desktop

// SPDX-License-Identifier: GPL-3.0-or-later
#include "desktop/session_end.hpp"

#include <QGuiApplication>
#include <utility>

namespace ej::desktop
{

SessionEnd::SessionEnd(std::function<void()> flush, QObject* parent)
    : QObject(parent), m_Flush(std::move(flush)), m_Signals([] { QCoreApplication::quit(); })
{
    if (auto* gui = qobject_cast<QGuiApplication*>(QCoreApplication::instance()))
    {
        // Direct, because the system goes on as soon as the signal returns.
        connect(gui, &QGuiApplication::commitDataRequest, this, [this] { m_Flush(); }, Qt::DirectConnection);
    }
}

} // namespace ej::desktop

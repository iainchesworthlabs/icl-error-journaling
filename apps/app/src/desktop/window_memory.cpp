// SPDX-License-Identifier: GPL-3.0-or-later
#include "desktop/window_memory.hpp"

#include <QEvent>
#include <QGuiApplication>
#include <QScreen>
#include <QSettings>
#include <algorithm>
#include <utility>

namespace ej::desktop
{

namespace
{
const QString KEY_GEOMETRY = QStringLiteral("window/geometry");
const QString KEY_MAXIMISED = QStringLiteral("window/maximised");
// The part of the top edge that must be on a screen.
constexpr int GRIP_WIDTH = 100;
constexpr int GRIP_HEIGHT = 30;
} // namespace

std::optional<QRect> usable_geometry(const QRect& saved, const QList<QRect>& available)
{
    if (saved.isEmpty())
    {
        return std::nullopt;
    }
    const QRect top_edge(saved.topLeft(), QSize(saved.width(), GRIP_HEIGHT));
    const QRect* screen = nullptr;
    int widest = 0;
    for (const QRect& candidate : available)
    {
        const QRect seen = candidate.intersected(top_edge);
        if (seen.height() == GRIP_HEIGHT && seen.width() > widest)
        {
            widest = seen.width();
            screen = &candidate;
        }
    }
    if (screen == nullptr || widest < std::min(GRIP_WIDTH, saved.width()))
    {
        return std::nullopt;
    }
    return QRect(saved.topLeft(), saved.size().boundedTo(screen->size()));
}

WindowMemory::WindowMemory(QString file, std::chrono::milliseconds settle, QObject* parent)
    : QObject(parent), m_File(std::move(file))
{
    m_Settle.setSingleShot(true);
    m_Settle.setInterval(settle);
    connect(&m_Settle, &QTimer::timeout, this, &WindowMemory::keep);
}

QVariantMap WindowMemory::properties() const
{
    const QSettings settings(m_File, QSettings::IniFormat);
    QList<QRect> available;
    for (const QScreen* screen : QGuiApplication::screens())
    {
        available.append(screen->availableGeometry());
    }
    QVariantMap properties;
    if (const auto geometry = usable_geometry(settings.value(KEY_GEOMETRY).toRect(), available))
    {
        properties.insert(QStringLiteral("x"), geometry->x());
        properties.insert(QStringLiteral("y"), geometry->y());
        properties.insert(QStringLiteral("width"), geometry->width());
        properties.insert(QStringLiteral("height"), geometry->height());
    }
    if (settings.value(KEY_MAXIMISED).toBool())
    {
        properties.insert(QStringLiteral("visibility"), QVariant::fromValue(QWindow::Maximized));
    }
    return properties;
}

void WindowMemory::follow(QWindow& window)
{
    m_Window = &window;
    const auto settle = [this] { m_Settle.start(); };
    connect(&window, &QWindow::xChanged, this, settle);
    connect(&window, &QWindow::yChanged, this, settle);
    connect(&window, &QWindow::widthChanged, this, settle);
    connect(&window, &QWindow::heightChanged, this, settle);
    connect(&window, &QWindow::windowStateChanged, this, settle);
    window.installEventFilter(this);
}

bool WindowMemory::eventFilter(QObject* watched, QEvent* event)
{
    if (event->type() == QEvent::Close && m_Settle.isActive())
    {
        m_Settle.stop();
        keep();
    }
    return QObject::eventFilter(watched, event);
}

void WindowMemory::keep()
{
    if (m_Window == nullptr)
    {
        return;
    }
    // A minimised, hidden or full-screen window says nothing about where the person wants it next time.
    const QWindow::Visibility visibility = m_Window->visibility();
    if (visibility != QWindow::Windowed && visibility != QWindow::Maximized)
    {
        return;
    }
    QSettings settings(m_File, QSettings::IniFormat);
    settings.setValue(KEY_MAXIMISED, visibility == QWindow::Maximized);
    if (visibility == QWindow::Windowed)
    {
        // The place from before the window was maximised stays, for when it is made small again.
        settings.setValue(KEY_GEOMETRY, m_Window->geometry());
    }
    settings.sync();
}

} // namespace ej::desktop

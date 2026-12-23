// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <QList>
#include <QObject>
#include <QPointer>
#include <QRect>
#include <QString>
#include <QTimer>
#include <QVariantMap>
#include <QWindow>
#include <chrono>
#include <optional>

namespace ej::desktop
{

/// `saved` as it can be used on the screens there are now (`available`: each one without its task bar and panels): no
/// larger than its screen. Nothing when too little of its top edge, which a person needs to move a window, is on a
/// screen: a monitor was taken away.
[[nodiscard]] std::optional<QRect> usable_geometry(const QRect& saved, const QList<QRect>& available);

/// Opens the window with the size, the place and the maximised state it had last time. They are kept in a small file
/// beside the data, outside the store. On Wayland the system decides the place, and the size is what comes back.
class WindowMemory : public QObject
{
    Q_OBJECT

public:
    /// `settle` is how long a window must stay as it is before that is kept, so that moving it does not write
    /// all the way, and so that a window on its way to being maximised is not taken for a large one.
    explicit WindowMemory(QString file, std::chrono::milliseconds settle = std::chrono::milliseconds(500),
                          QObject* parent = nullptr);

    /// The initial properties of the QML window; empty when nothing usable is kept.
    [[nodiscard]] QVariantMap properties() const;

    void follow(QWindow& window);

protected:
    bool eventFilter(QObject* watched, QEvent* event) override;

private:
    void keep();

    QString m_File;
    QPointer<QWindow> m_Window;
    QTimer m_Settle;
};

} // namespace ej::desktop

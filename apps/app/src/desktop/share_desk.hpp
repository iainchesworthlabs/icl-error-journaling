// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "error_journaling/share.hpp"

#include <QObject>
#include <QString>
#include <QUrl>
#include <optional>

namespace ej::desktop
{

/// The share sheet of a system that has none for a desktop program (Windows and Linux). It holds what is to be shared,
/// and `platform/desktop/SharePanel.qml` asks what to do with it: copy the text, or save it as a file. Both count as
/// shared. One share at a time; a new one cancels the one before it. GUI thread only.
class ShareDesk final : public QObject, public bridge::Share
{
    Q_OBJECT

public:
    explicit ShareDesk(QObject* parent = nullptr);

    [[nodiscard]] bool available() const noexcept override
    {
        return true;
    }
    void present(bridge::ShareRequest request, bridge::ShareCallback done) override;

    /// Puts the text on the clipboard. A file has no text to copy: the share fails.
    Q_INVOKABLE void copy();
    /// Saves the text, or a copy of the file, at `place`.
    Q_INVOKABLE void saveTo(const QUrl& place);
    Q_INVOKABLE void cancel();

    /// Writes the text, or a copy of the file, at `path`. False when it cannot.
    [[nodiscard]] static bool save(const bridge::ShareRequest& request, const QString& path);

signals:
    /// There is something to share. `isText` is false for a file, which can only be saved. `fileName` is the name to
    /// offer.
    void asked(bool isText, const QString& fileName);

private:
    struct Asked
    {
        bridge::ShareRequest m_Request;
        bridge::ShareCallback m_Done;
    };

    void finish(bridge::ShareOutcome outcome);

    std::optional<Asked> m_Asked;
};

} // namespace ej::desktop

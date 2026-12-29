// SPDX-License-Identifier: GPL-3.0-or-later
#include "desktop/share_desk.hpp"

#include "viewmodel/chosen_file.hpp"

#include <QByteArray>
#include <QClipboard>
#include <QFile>
#include <QGuiApplication>
#include <QSaveFile>
#include <utility>

namespace ej::desktop
{

ShareDesk::ShareDesk(QObject* parent) : QObject(parent) {}

void ShareDesk::present(bridge::ShareRequest request, bridge::ShareCallback done)
{
    cancel();
    const bool is_text = request.m_File.empty();
    const QString file_name = is_text ? QString::fromStdString(request.m_FileName)
                                      : QString::fromStdU16String(request.m_File.filename().u16string());
    m_Asked = Asked{std::move(request), std::move(done)};
    emit asked(is_text, file_name);
}

void ShareDesk::copy()
{
    if (!m_Asked)
    {
        return;
    }
    QClipboard* clipboard = QGuiApplication::clipboard();
    if (clipboard == nullptr || !m_Asked->m_Request.m_File.empty())
    {
        finish(bridge::ShareOutcome::FAILED);
        return;
    }
    clipboard->setText(QString::fromStdString(m_Asked->m_Request.m_Text));
    finish(bridge::ShareOutcome::SHARED);
}

void ShareDesk::saveTo(const QUrl& place)
{
    if (m_Asked)
    {
        finish(save(m_Asked->m_Request, place.toLocalFile()) ? bridge::ShareOutcome::SHARED
                                                             : bridge::ShareOutcome::FAILED);
    }
}

void ShareDesk::cancel()
{
    if (m_Asked)
    {
        finish(bridge::ShareOutcome::CANCELLED);
    }
}

bool ShareDesk::save(const bridge::ShareRequest& request, const QString& path)
{
    QByteArray content = QByteArray::fromStdString(request.m_Text);
    if (!request.m_File.empty())
    {
        QFile source(request.m_File);
        if (!source.open(QIODevice::ReadOnly))
        {
            return false;
        }
        content = source.readAll();
        if (source.error() != QFileDevice::NoError)
        {
            return false;
        }
    }
    // The file that was there stays whole until the new one is complete.
    QSaveFile file(path);
    if (!file.open(QIODevice::WriteOnly))
    {
        return viewmodel::write_in_place(path, content);
    }
    return file.write(content) == content.size() && file.commit();
}

void ShareDesk::finish(bridge::ShareOutcome outcome)
{
    // Taken first: the callback may start another share.
    const Asked asked = *std::exchange(m_Asked, std::nullopt);
    if (asked.m_Done)
    {
        asked.m_Done(bridge::ShareResult{outcome, {}, {}});
    }
}

} // namespace ej::desktop

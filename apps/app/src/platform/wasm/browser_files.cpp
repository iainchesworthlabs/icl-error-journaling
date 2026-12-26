// SPDX-License-Identifier: GPL-3.0-or-later
#include "platform/wasm/browser_files.hpp"

#include "error_journaling/document_types.hpp"

#include <QtGui/private/qwasmlocalfileaccess_p.h>

#include <QByteArray>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QStandardPaths>
#include <QString>
#include <filesystem>
#include <functional>
#include <string>
#include <utility>

namespace ej::app
{

namespace
{

using ej::bridge::PickOutcome;
using ej::bridge::PickResult;
using ej::bridge::ShareOutcome;
using ej::bridge::ShareResult;

class BrowserShare final : public ej::bridge::Share
{
public:
    [[nodiscard]] bool available() const noexcept override
    {
        return false;
    }

    void present(ej::bridge::ShareRequest request, ej::bridge::ShareCallback done) override
    {
        ShareOutcome outcome = ShareOutcome::UNAVAILABLE;
        if (!request.m_File.empty())
        {
            QFile file(QString::fromStdU16String(request.m_File.u16string()));
            outcome = ShareOutcome::FAILED;
            if (file.open(QIODevice::ReadOnly))
            {
                QWasmLocalFileAccess::saveFile(file.readAll(), QFileInfo(file).fileName().toStdString());
                outcome = ShareOutcome::SHARED;
            }
        }
        if (done)
        {
            done(ShareResult{outcome, {}, {}});
        }
    }
};

/// One use of the file dialog. The callbacks of Qt share it.
struct Pick
{
    std::function<void(const PickResult&)> m_Done;
    QString m_Name;
    QByteArray m_Data;

    void finish(PickOutcome outcome, std::filesystem::path path = {})
    {
        if (auto done = std::exchange(m_Done, nullptr))
        {
            done(PickResult{outcome, std::move(path)});
        }
    }

    void keep()
    {
        // The name comes from the browser: only its last part is used.
        const QString path =
            QDir(QStandardPaths::writableLocation(QStandardPaths::TempLocation)).filePath(QFileInfo(m_Name).fileName());
        QFile file(path);
        if (!file.open(QIODevice::WriteOnly) || file.write(m_Data) != m_Data.size())
        {
            finish(PickOutcome::FAILED);
            return;
        }
        file.close();
        finish(PickOutcome::PICKED, std::filesystem::path(path.toStdU16String()));
    }
};

class BrowserDocumentPicker final : public ej::bridge::DocumentPicker
{
public:
    void pick_configuration(std::function<void(const PickResult&)> done) override
    {
        auto pick = std::make_shared<Pick>();
        pick->m_Done = std::move(done);
        QWasmLocalFileAccess::openFile(
            ".ejconfig,.json,application/json",
            [pick](bool selected)
            {
                if (!selected)
                {
                    pick->finish(PickOutcome::CANCELLED);
                }
            },
            [pick](std::uint64_t size, const std::string& name) -> char*
            {
                pick->m_Name = QString::fromStdString(name);
                // Only one byte over the limit is kept of a file that is too large, and the importer refuses it with
                // its own message.
                if (size > ej::bridge::CONFIG_MAX_BYTES)
                {
                    pick->m_Data.fill(' ', static_cast<qsizetype>(ej::bridge::CONFIG_MAX_BYTES + 1));
                    pick->keep();
                    return nullptr;
                }
                pick->m_Data.resize(static_cast<qsizetype>(size));
                return pick->m_Data.data();
            },
            [pick] { pick->keep(); });
    }
};

} // namespace

std::unique_ptr<ej::bridge::Share> make_browser_share()
{
    return std::make_unique<BrowserShare>();
}

std::unique_ptr<ej::bridge::DocumentPicker> make_browser_document_picker()
{
    return std::make_unique<BrowserDocumentPicker>();
}

} // namespace ej::app

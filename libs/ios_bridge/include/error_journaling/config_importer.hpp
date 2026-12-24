// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "error_journaling/document_picker.hpp"

#include <QObject>
#include <QString>
#include <QStringList>
#include <cstddef>
#include <functional>

namespace ej::bridge
{

/// Whose the files are that the importer is given.
enum class ImportedFiles
{
    COPIES,    ///< The system or the picker made each one for this import (a phone), so it is deleted afterwards.
    ORIGINALS, ///< The person's own files (a computer): they are read and never deleted.
};

/// Takes a setup file from the picker or the open-file event to the settings, and deletes it. The file holds
/// work-specific values: a copy left in Documents/Inbox would be backed up and would outlive the import, so it is
/// deleted on every outcome (imported, refused, too large, unreadable). On a computer the file is the person's own, and
/// it stays (`ImportedFiles::ORIGINALS`).
///
/// It does not read or parse the file. It checks the size first (the Stage 1 limit of 1 MiB) so an oversize file is
/// never handed on, then calls `load` with the path; the settings model (`SettingsModel::loadImport`) reads it, checks
/// it and reports `importPrepared` or `importFailed`, and the caller connects either to `load_finished()`, which
/// deletes the file and moves to the next. Its own refusals come as `failed`, with plain-English messages. One file at
/// a time; the rest wait. Main thread only.
class ConfigImporter : public QObject
{
    Q_OBJECT

public:
    using Load = std::function<void(const QString& path)>;

    explicit ConfigImporter(Load load, ImportedFiles files = ImportedFiles::COPIES, QObject* parent = nullptr);

    /// A file from the open-file event or the picker. A `.ejconfig` and a `.json` are treated alike.
    void import_file(const QString& path);

    /// Shows the picker and imports what it returns. Cancelled is silent; anything else that is not a file gives one
    /// `failed` message.
    void pick_and_import(DocumentPicker& picker);

    /// The file handed to `load` has been dealt with, whatever the result: delete it if it is a copy, and go on.
    void load_finished();

    [[nodiscard]] bool busy() const noexcept
    {
        return m_Busy;
    }

signals:
    /// The importer itself refused the file or the picker failed. The settings model reports its own refusals.
    void failed(const QStringList& messages);
    /// Nothing is being imported and nothing is waiting.
    void idle();

private:
    void next();
    void finished_with(const QString& path) const;

    Load m_Load;
    ImportedFiles m_Files;
    QStringList m_Waiting;
    QString m_Current;
    bool m_Busy = false;
};

/// Removes the files a past import may have left: `Documents/Inbox` (where the system copies a file opened in the
/// application), the directory the export is written to, and the directory the Android picker and "Open with" copy to.
/// Run at launch. Returns how many files went; a directory that does not exist is not an error and nothing else is
/// touched. An empty `documents_directory` leaves the Inbox alone: on a computer a folder of that name in Documents is
/// the person's own.
std::size_t purge_import_leftovers(const QString& documents_directory, const QString& temporary_directory);

/// The directory under the temporary directory that the export is written to.
[[nodiscard]] QString export_directory(const QString& temporary_directory);

/// The directory under the temporary directory that Android copies a picked or opened setup file to
/// (`android_import_directory_name`). It is purged at launch on every platform, and empty where nothing writes to it.
[[nodiscard]] QString import_directory(const QString& temporary_directory);

} // namespace ej::bridge

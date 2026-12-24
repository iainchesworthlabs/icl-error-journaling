// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "error_journaling/log_repository.hpp"
#include "error_journaling/result.hpp"
#include "error_journaling/share.hpp"
#include "error_journaling/share_presenter.hpp"
#include "error_journaling/storage_error.hpp"
#include "viewmodel/configuration_source.hpp"
#include "viewmodel/environment.hpp"
#include "viewmodel/log_range.hpp"
#include "viewmodel/storage_gateway.hpp"

#include <QObject>
#include <QString>
#include <chrono>
#include <cstddef>
#include <optional>
#include <string>
#include <vector>

namespace ej::viewmodel
{

/// The Export as CSV page behind History: a range of dates, what is in it, and the file (docs/plan/v1.1.md, item 2).
///
/// `refresh`, which the page calls when it opens, reads the list of logs; a change of the range then only counts again.
/// `exportFile` reads the logs of the range one at a time, oldest first, makes the rows with the names of people at the
/// level of the setting, writes one file and gives it to the share sheet, which removes the file when it has ended
/// (`SharePresenter::present_temporary_file`).
///
/// The export does not mark a log as shared: a table of several days is not the log that the day has to send.
///
/// The dates of the range are ISO text for QML ("2026-11-07"). They are never later than today (or than the newest
/// log), and the first is never after the last: setting one past the other moves the other.
///
/// The references are not owned; all must outlive the model. GUI thread only.
class CsvExportModel : public QObject
{
    Q_OBJECT
    /// 0 the last 7 days, 1 the last 30 days, 2 all days, 3 dates that the person set.
    Q_PROPERTY(int range READ range WRITE set_range NOTIFY rangeChanged)
    Q_PROPERTY(QString fromDate READ from_date WRITE set_from_date NOTIFY rangeChanged)
    Q_PROPERTY(QString toDate READ to_date WRITE set_to_date NOTIFY rangeChanged)
    /// "9 Oct 2026".
    Q_PROPERTY(QString fromText READ from_text NOTIFY rangeChanged)
    Q_PROPERTY(QString toText READ to_text NOTIFY rangeChanged)
    /// The dates that can be set: from the first log to today.
    Q_PROPERTY(QString firstDate READ first_date NOTIFY rangeChanged)
    Q_PROPERTY(QString lastDate READ last_date NOTIFY rangeChanged)
    /// "9 logs, 74 entries. Today’s log is in the file."
    Q_PROPERTY(QString summaryText READ summary_text NOTIFY rangeChanged)
    /// There is something to export and no export is under way.
    Q_PROPERTY(bool ready READ ready NOTIFY readyChanged)
    /// From `exportFile` until the sheet has ended.
    Q_PROPERTY(bool exporting READ exporting NOTIFY readyChanged)
    Q_PROPERTY(bool available READ available CONSTANT)

public:
    enum Range
    {
        LAST_7_DAYS,
        LAST_30_DAYS,
        ALL,
        CUSTOM
    };

    /// `directory` is where the file is made (`ej::bridge::export_directory`), which the launch empties. `available` is
    /// whether the platform has a share sheet; without one QML leaves the page out.
    CsvExportModel(const Environment& environment, StorageGateway& gateway, const ConfigurationSource& configuration,
                   ej::bridge::Share& share, bool available, QString directory, QObject* parent = nullptr);

    [[nodiscard]] int range() const noexcept
    {
        return m_Range;
    }
    void set_range(int range);
    [[nodiscard]] QString from_date() const;
    void set_from_date(const QString& date);
    [[nodiscard]] QString to_date() const;
    void set_to_date(const QString& date);
    [[nodiscard]] QString from_text() const;
    [[nodiscard]] QString to_text() const;
    [[nodiscard]] QString first_date() const;
    [[nodiscard]] QString last_date() const;
    [[nodiscard]] QString summary_text() const;
    [[nodiscard]] bool ready() const noexcept
    {
        return m_Entries > 0 && !m_Exporting;
    }
    [[nodiscard]] bool exporting() const noexcept
    {
        return m_Exporting;
    }
    [[nodiscard]] bool available() const noexcept
    {
        return m_Available;
    }

    /// Reads the list of logs again. The range stays; its dates follow today, unless the person set them.
    Q_INVOKABLE void refresh();

    /// Makes the file and opens the share sheet. Does nothing unless `ready`. Ends with one `exportFinished`.
    Q_INVOKABLE void exportFile();

    /// Says where the popover of the next export points, as `ShareService::setAnchor` does.
    Q_INVOKABLE void setAnchor(qreal x, qreal y, qreal width, qreal height);

signals:
    void rangeChanged();
    void readyChanged();

    /// The list of logs could not be read.
    void refreshFailed();

    /// `outcome` is "shared", "cancelled", "unavailable" or "failed".
    void exportFinished(const QString& outcome);

private:
    using Date = std::chrono::year_month_day;

    void list_arrived(const Result<std::vector<LogSummary>, StorageError>& result);
    /// Moves the dates to the range and counts what is in them.
    void apply_range();
    void count_logs();
    [[nodiscard]] bool in_range(const LogSummary& log) const;
    void present(const QString& path, const std::optional<ej::bridge::ShareAnchor>& anchor);
    void finish(const QString& outcome);

    Environment m_Environment;
    StorageGateway& m_Gateway;
    const ConfigurationSource& m_Configuration;
    ej::bridge::SharePresenter m_Presenter;
    bool m_Available;
    QString m_Directory;
    LogRangeReader m_Reader;

    std::vector<LogSummary> m_Logs; // oldest first
    Range m_Range = LAST_30_DAYS;
    Date m_First; // the bounds of the two dates
    Date m_Last;
    Date m_From;
    Date m_To;
    std::size_t m_LogCount = 0;
    std::size_t m_Entries = 0;
    bool m_WithOpenLog = false;

    bool m_Exporting = false;
    std::string m_Text;                              // the file as it is made
    std::optional<ej::bridge::ShareAnchor> m_Anchor; // set by `setAnchor`, taken by the next export
};

} // namespace ej::viewmodel

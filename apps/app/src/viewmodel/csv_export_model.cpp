// SPDX-License-Identifier: GPL-3.0-or-later
#include "viewmodel/csv_export_model.hpp"

#include "error_journaling/csv_export.hpp"
#include "error_journaling/error_counts.hpp"
#include "viewmodel/export_context_builder.hpp"

#include <QDate>
#include <QDir>
#include <QPointer>
#include <algorithm>
#include <filesystem>
#include <utility>

namespace ej::viewmodel
{

namespace bridge = ej::bridge;

namespace
{

QString iso_text(std::chrono::year_month_day date)
{
    // The parts, not QDate's std::chrono members: Qt leaves those out where the standard library's calendar is not
    // complete, which is so on Android.
    return QDate(static_cast<int>(date.year()), static_cast<int>(static_cast<unsigned>(date.month())),
                 static_cast<int>(static_cast<unsigned>(date.day())))
        .toString(Qt::ISODate);
}

std::optional<std::chrono::year_month_day> parse_iso(const QString& text)
{
    const QDate date = QDate::fromString(text, Qt::ISODate);
    if (!date.isValid())
    {
        return std::nullopt;
    }
    return std::chrono::year_month_day{std::chrono::year{date.year()},
                                       std::chrono::month{static_cast<unsigned>(date.month())},
                                       std::chrono::day{static_cast<unsigned>(date.day())}};
}

QString outcome_name(bridge::ShareOutcome outcome)
{
    switch (outcome)
    {
    case bridge::ShareOutcome::SHARED:
        return QStringLiteral("shared");
    case bridge::ShareOutcome::CANCELLED:
        return QStringLiteral("cancelled");
    case bridge::ShareOutcome::UNAVAILABLE:
        return QStringLiteral("unavailable");
    case bridge::ShareOutcome::FAILED:
        break;
    }
    return QStringLiteral("failed");
}

} // namespace

CsvExportModel::CsvExportModel(const Environment& environment, StorageGateway& gateway,
                               const ConfigurationSource& configuration, bridge::Share& share, bool available,
                               QString directory, QObject* parent)
    : QObject(parent), m_Environment(environment), m_Gateway(gateway), m_Configuration(configuration),
      m_Presenter(share), m_Available(available), m_Directory(std::move(directory)), m_Reader(gateway),
      m_First(local_today(environment)), m_Last(m_First), m_From(m_First), m_To(m_First)
{
}

// ----------------------------------------------------------------------------------------------------------- range

QString CsvExportModel::from_date() const
{
    return iso_text(m_From);
}

QString CsvExportModel::to_date() const
{
    return iso_text(m_To);
}

QString CsvExportModel::from_text() const
{
    return full_date_text(m_From);
}

QString CsvExportModel::to_text() const
{
    return full_date_text(m_To);
}

QString CsvExportModel::first_date() const
{
    return iso_text(m_First);
}

QString CsvExportModel::last_date() const
{
    return iso_text(m_Last);
}

QString CsvExportModel::summary_text() const
{
    if (m_LogCount == 0)
    {
        return tr("There are no logs on these days.");
    }
    const QString logs = m_LogCount == 1 ? tr("1 log") : tr("%1 logs").arg(m_LogCount);
    const QString entries = m_Entries == 1 ? tr("1 entry") : tr("%1 entries").arg(m_Entries);
    const QString counts = tr("%1, %2.").arg(logs, entries);
    return m_WithOpenLog ? tr("%1 Today’s log is in the file.").arg(counts) : counts;
}

void CsvExportModel::set_range(int range)
{
    if (range < LAST_7_DAYS || range > CUSTOM || range == m_Range)
    {
        return;
    }
    m_Range = static_cast<Range>(range);
    apply_range();
}

void CsvExportModel::set_from_date(const QString& date)
{
    const auto parsed = parse_iso(date);
    if (!parsed || *parsed == m_From)
    {
        return;
    }
    m_Range = CUSTOM;
    m_From = std::clamp(*parsed, m_First, m_Last);
    m_To = std::max(m_From, m_To);
    count_logs();
}

void CsvExportModel::set_to_date(const QString& date)
{
    const auto parsed = parse_iso(date);
    if (!parsed || *parsed == m_To)
    {
        return;
    }
    m_Range = CUSTOM;
    m_To = std::clamp(*parsed, m_First, m_Last);
    m_From = std::min(m_From, m_To);
    count_logs();
}

void CsvExportModel::apply_range()
{
    const Date today = local_today(m_Environment);
    m_First = m_Logs.empty() ? today : std::min(m_Logs.front().m_Header.m_LocalDate, today);
    // A log can have a later date than today when the device has moved to a zone that is behind.
    m_Last = m_Logs.empty() ? today : std::max(m_Logs.back().m_Header.m_LocalDate, today);
    switch (m_Range)
    {
    case LAST_7_DAYS:
        m_From = first_day_of(CountRange::LAST_7_DAYS, today).value_or(m_First);
        m_To = m_Last;
        break;
    case LAST_30_DAYS:
        m_From = first_day_of(CountRange::LAST_30_DAYS, today).value_or(m_First);
        m_To = m_Last;
        break;
    case ALL:
        m_From = m_First;
        m_To = m_Last;
        break;
    case CUSTOM:
        m_From = std::clamp(m_From, m_First, m_Last);
        m_To = std::clamp(m_To, m_From, m_Last);
        break;
    }
    count_logs();
}

bool CsvExportModel::in_range(const LogSummary& log) const
{
    return log.m_Header.m_LocalDate >= m_From && log.m_Header.m_LocalDate <= m_To;
}

void CsvExportModel::count_logs()
{
    m_LogCount = 0;
    m_Entries = 0;
    m_WithOpenLog = false;
    for (const LogSummary& log : m_Logs)
    {
        if (in_range(log))
        {
            ++m_LogCount;
            m_Entries += log.m_LiveEntryCount;
            m_WithOpenLog = m_WithOpenLog || !log.m_Archived;
        }
    }
    emit rangeChanged();
    emit readyChanged();
}

void CsvExportModel::refresh()
{
    m_Gateway.run([](StorageContext& context) { return context.m_Logs.list_logs(); },
                  [self = QPointer<CsvExportModel>(this)](const Result<std::vector<LogSummary>, StorageError>& result)
                  {
                      if (self)
                      {
                          self->list_arrived(result);
                      }
                  });
}

void CsvExportModel::list_arrived(const Result<std::vector<LogSummary>, StorageError>& result)
{
    if (!result)
    {
        emit refreshFailed();
        return;
    }
    m_Logs = *result;
    std::ranges::stable_sort(m_Logs,
                             [](const LogSummary& a, const LogSummary& b)
                             {
                                 if (a.m_Header.m_LocalDate != b.m_Header.m_LocalDate)
                                 {
                                     return a.m_Header.m_LocalDate < b.m_Header.m_LocalDate;
                                 }
                                 return a.m_CreatedUtc < b.m_CreatedUtc;
                             });
    apply_range();
}

// ---------------------------------------------------------------------------------------------------------- export

void CsvExportModel::setAnchor(qreal x, qreal y, qreal width, qreal height)
{
    m_Anchor = bridge::ShareAnchor{x, y, width, height};
}

void CsvExportModel::exportFile()
{
    // The anchor is for this call only, taken whatever happens to it.
    const std::optional<bridge::ShareAnchor> anchor = std::exchange(m_Anchor, std::nullopt);
    if (!ready())
    {
        return;
    }
    m_Exporting = true;
    emit readyChanged();

    std::vector<LogId> logs;
    for (const LogSummary& log : m_Logs)
    {
        if (in_range(log))
        {
            logs.push_back(log.m_Id);
        }
    }
    // The name of the file is of the range now; the person can change the range while the logs are read.
    const QString dates = m_From == m_To ? from_date() : QStringLiteral("%1-to-%2").arg(from_date(), to_date());
    const QString path = QDir(m_Directory).filePath(QStringLiteral("field-test-%1.csv").arg(dates));

    m_Text = csv_header();
    m_Reader.read(
        std::move(logs),
        [this](const StoredLog& log)
        {
            // The context refers into the configuration, which can change between two logs, so each log has its own.
            const auto rows =
                render_csv_rows(log.m_Log, ExportContextBuilder(m_Configuration, m_Environment).build_for_sharing());
            if (!rows)
            {
                return false;
            }
            m_Text += *rows;
            return true;
        },
        [this, path, anchor](bool ok)
        {
            std::string text = std::exchange(m_Text, {});
            if (!ok || !QDir().mkpath(m_Directory))
            {
                finish(QStringLiteral("failed"));
                return;
            }
            m_Gateway.run(
                [file = path.toStdString(), text = std::move(text)](StorageContext& context)
                { return context.m_Config.write_file(file, text); },
                [self = QPointer<CsvExportModel>(this), path, anchor](const Result<void, StorageError>& result)
                {
                    if (!self)
                    {
                        return;
                    }
                    if (result)
                    {
                        self->present(path, anchor);
                    }
                    else
                    {
                        self->finish(QStringLiteral("failed"));
                    }
                });
        });
}

void CsvExportModel::present(const QString& path, const std::optional<bridge::ShareAnchor>& anchor)
{
    m_Presenter.present_temporary_file(
        std::filesystem::path(path.toStdU16String()),
        [self = QPointer<CsvExportModel>(this)](const bridge::ShareResult& result)
        {
            if (self)
            {
                self->finish(outcome_name(result.m_Outcome));
            }
        },
        anchor);
}

void CsvExportModel::finish(const QString& outcome)
{
    m_Exporting = false;
    emit readyChanged();
    emit exportFinished(outcome);
}

} // namespace ej::viewmodel

// SPDX-License-Identifier: GPL-3.0-or-later
#include "viewmodel/log_range.hpp"

#include "error_journaling/export_format.hpp"
#include "error_journaling/log_repository.hpp"
#include "error_journaling/storage_error.hpp"
#include "error_journaling/time_zone_provider.hpp"

#include <QCoreApplication>
#include <cstddef>
#include <utility>

namespace ej::viewmodel
{

namespace
{

QString day_and_month(std::chrono::year_month_day date)
{
    const unsigned month = static_cast<unsigned>(date.month());
    return QStringLiteral("%1 %2")
        .arg(static_cast<unsigned>(date.day()))
        .arg(QString::fromUtf8(export_format::MONTH_NAMES[month - 1].data(), 3));
}

} // namespace

std::chrono::year_month_day local_today(const Environment& environment)
{
    const UtcMillis now = environment.m_Clock.now();
    if (const auto local = environment.m_Zones.to_local(Timestamp{now, environment.m_Zone.current()}); local)
    {
        return local->m_Date;
    }
    // A zone that is not known: the date in UTC is at most one day out.
    return std::chrono::floor<std::chrono::days>(now);
}

QString full_date_text(std::chrono::year_month_day date)
{
    if (!date.ok())
    {
        return {};
    }
    return QStringLiteral("%1 %2").arg(day_and_month(date)).arg(static_cast<int>(date.year()));
}

QString date_range_text(std::chrono::year_month_day from, std::chrono::year_month_day to)
{
    if (!from.ok() || !to.ok() || from == to)
    {
        return full_date_text(to);
    }
    QString start;
    if (from.year() != to.year())
    {
        start = full_date_text(from);
    }
    else if (from.month() != to.month())
    {
        start = day_and_month(from);
    }
    else
    {
        start = QString::number(static_cast<unsigned>(from.day()));
    }
    return QCoreApplication::translate("LogRange", "%1 to %2").arg(start, full_date_text(to));
}

struct LogRangeReader::Run
{
    StorageGateway& m_Gateway;
    std::vector<LogId> m_Logs;
    std::size_t m_Next = 0;
    LogArrived m_Arrived;
    Finished m_Finished;
};

void LogRangeReader::read(std::vector<LogId> logs, LogArrived arrived, Finished finished)
{
    m_Run = std::make_shared<Run>(Run{m_Gateway, std::move(logs), 0, std::move(arrived), std::move(finished)});
    next(std::shared_ptr<Run>(m_Run));
}

void LogRangeReader::cancel()
{
    m_Run.reset();
}

void LogRangeReader::next(const std::shared_ptr<Run>& run)
{
    if (run->m_Next == run->m_Logs.size())
    {
        run->m_Finished(true);
        return;
    }
    const LogId id = run->m_Logs[run->m_Next++];
    // The reader alone keeps the run alive, so that a cancelled one, or one whose reader has gone, is not called back.
    run->m_Gateway.run([id](StorageContext& context) { return context.m_Logs.load_log(id); },
                       [weak = std::weak_ptr<Run>(run)](const Result<StoredLog, StorageError>& log)
                       {
                           const std::shared_ptr<Run> held = weak.lock();
                           if (!held)
                           {
                               return;
                           }
                           const bool deleted = !log && log.error().m_Kind == StorageErrorKind::NOT_FOUND;
                           if (!deleted && (!log || !held->m_Arrived(*log)))
                           {
                               held->m_Finished(false);
                               return;
                           }
                           next(held);
                       });
}

} // namespace ej::viewmodel

// SPDX-License-Identifier: GPL-3.0-or-later
#include "viewmodel/recovery_notice.hpp"

#include <QCoreApplication>
#include <cstddef>

namespace ej::viewmodel
{

namespace
{

constexpr const char* CONTEXT = "ej::viewmodel::RecoveryNotice";

QString text(const char* source)
{
    return QCoreApplication::translate(CONTEXT, source);
}

/// A sentence that counts something: the singular sentence for one, the plural one (with `%1`) for any other number.
QString counted(std::size_t count, const char* singular, const char* plural)
{
    if (count == 1)
    {
        return text(singular);
    }
    return text(plural).arg(static_cast<qulonglong>(count));
}

} // namespace

QString recovery_notice(const RecoveryReport& report)
{
    switch (report.m_Outcome)
    {
    case RecoveryOutcome::CLEAN:
        return {};
    case RecoveryOutcome::REPLAYED:
        return counted(report.m_ReplayedRecords,
                       "The app stopped incorrectly the last time. It got 1 change back. Your log is up to date.",
                       "The app stopped incorrectly the last time. It got %1 changes back. Your log is up to date.");
    case RecoveryOutcome::REBUILT:
        return counted(report.m_RebuiltRecords,
                       "The app stopped incorrectly the last time. It made your log again from 1 saved record.",
                       "The app stopped incorrectly the last time. It made your log again from %1 saved records.");
    case RecoveryOutcome::PARTIAL_LOSS:
        return counted(report.m_DiscardedRecords,
                       "The app repaired your log, but it could not read 1 saved record. That record is not in the "
                       "log. Make sure that today's entries are correct.",
                       "The app repaired your log, but it could not read %1 saved records. Those records are not in "
                       "the log. Make sure that today's entries are correct.");
    case RecoveryOutcome::UNRECOVERABLE:
        return text("The app could not repair today's log. It started a new, empty log.");
    }
    return {};
}

} // namespace ej::viewmodel

// SPDX-License-Identifier: GPL-3.0-or-later
#include "viewmodel/error_counts_model.hpp"

#include "error_journaling/configuration.hpp"
#include "viewmodel/board_model.hpp"

#include <QPointer>
#include <algorithm>
#include <cstddef>
#include <optional>
#include <utility>

namespace ej::viewmodel
{

ErrorCountsModel::ErrorCountsModel(const Environment& environment, StorageGateway& gateway,
                                   const ConfigurationSource& configuration, QObject* parent)
    : QAbstractListModel(parent), m_Environment(environment), m_Gateway(gateway), m_Configuration(configuration),
      m_Reader(gateway)
{
}

void ErrorCountsModel::set_range(int range)
{
    if (range < static_cast<int>(CountRange::LAST_7_DAYS) || range > static_cast<int>(CountRange::ALL) ||
        range == this->range())
    {
        return;
    }
    m_Range = static_cast<CountRange>(range);
    emit rangeChanged();
    refresh();
}

int ErrorCountsModel::rowCount(const QModelIndex& parent) const
{
    return parent.isValid() ? 0 : static_cast<int>(m_Rows.size());
}

QVariant ErrorCountsModel::data(const QModelIndex& index, int role) const
{
    if (!checkIndex(index, CheckIndexOption::IndexIsValid | CheckIndexOption::ParentIsInvalid))
    {
        return {};
    }
    const Row& row = m_Rows[static_cast<std::size_t>(index.row())];
    switch (role)
    {
    case Qt::DisplayRole:
    case NAME:
        return row.m_Name;
    case TYPE_ID:
        return row.m_TypeId;
    case COUNT:
        return row.m_Count;
    case COLOUR_SLOT:
        return row.m_ColourSlot;
    default:
        return {};
    }
}

QHash<int, QByteArray> ErrorCountsModel::roleNames() const
{
    return {{TYPE_ID, "typeId"}, {NAME, "name"}, {COUNT, "count"}, {COLOUR_SLOT, "colourSlot"}};
}

void ErrorCountsModel::set_state(bool loading, bool failed)
{
    if (m_Loading != loading || m_Failed != failed)
    {
        m_Loading = loading;
        m_Failed = failed;
        emit loadingChanged();
    }
}

void ErrorCountsModel::refresh()
{
    m_Reader.cancel();
    set_state(true, false);
    m_Gateway.run([](StorageContext& context) { return context.m_Logs.list_logs(); },
                  [self = QPointer<ErrorCountsModel>(this),
                   serial = ++m_Serial](const Result<std::vector<LogSummary>, StorageError>& result)
                  {
                      ErrorCountsModel* model = self.data();
                      if (model != nullptr && serial == model->m_Serial)
                      {
                          model->list_arrived(result);
                      }
                  });
}

void ErrorCountsModel::list_arrived(const Result<std::vector<LogSummary>, StorageError>& result)
{
    if (!result)
    {
        set_state(false, true);
        return;
    }
    const std::chrono::year_month_day today = local_today(m_Environment);
    const std::optional<std::chrono::year_month_day> first = first_day_of(m_Range, today);

    std::vector<LogId> logs;
    std::optional<std::chrono::year_month_day> oldest;
    bool with_open_log = false;
    for (const LogSummary& summary : *result)
    {
        const std::chrono::year_month_day date = summary.m_Header.m_LocalDate;
        if (first && date < *first)
        {
            continue;
        }
        logs.push_back(summary.m_Id);
        oldest = oldest ? std::min(*oldest, date) : date;
        with_open_log = with_open_log || !summary.m_Archived;
    }

    // Every day of the range, with a log or not; for all days it starts at the first log.
    QString days = date_range_text(first.value_or(oldest.value_or(today)), today);
    if (with_open_log)
    {
        days = tr("%1, with today’s log").arg(days);
    }

    m_Counts = ErrorCounts{};
    m_Reader.read(
        std::move(logs),
        [this](const StoredLog& log)
        {
            m_Counts.add(log.m_Log);
            return true;
        },
        [this, days](bool ok) { read_finished(ok, days); });
}

void ErrorCountsModel::read_finished(bool ok, const QString& days)
{
    if (!ok)
    {
        set_state(false, true);
        return;
    }
    const std::vector<ErrorType>& types = m_Configuration.configuration().m_ErrorTypes;
    std::vector<Row> rows;
    for (const ErrorCount& count : m_Counts.sorted())
    {
        Row row;
        row.m_TypeId = QString::fromStdString(count.m_Type.format());
        row.m_Name = QString::fromStdString(count.m_Name);
        row.m_Count = static_cast<int>(count.m_Count);
        row.m_ColourSlot = NO_TILE_COLOUR;
        const auto type = std::ranges::find(types, count.m_Type, &ErrorType::m_Id);
        if (type != types.end())
        {
            row.m_Name = QString::fromStdString(type->m_Name);
            row.m_ColourSlot = tile_colour_slot(static_cast<std::size_t>(type - types.begin()));
        }
        else if (row.m_Name.isEmpty())
        {
            row.m_Name = tr("Unknown error type");
        }
        rows.push_back(std::move(row));
    }

    beginResetModel();
    m_Rows = std::move(rows);
    endResetModel();
    const auto total = static_cast<int>(m_Counts.total());
    m_TotalText = total == 1 ? tr("1 error") : tr("%1 errors").arg(total);
    m_DaysText = days;
    emit countsChanged();
    set_state(false, false);
}

} // namespace ej::viewmodel

// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "error_journaling/error_counts.hpp"
#include "error_journaling/log_repository.hpp"
#include "error_journaling/result.hpp"
#include "error_journaling/storage_error.hpp"
#include "viewmodel/configuration_source.hpp"
#include "viewmodel/environment.hpp"
#include "viewmodel/log_range.hpp"
#include "viewmodel/storage_gateway.hpp"

#include <QAbstractListModel>
#include <QByteArray>
#include <QHash>
#include <QModelIndex>
#include <QString>
#include <QVariant>
#include <Qt>
#include <cstdint>
#include <vector>

namespace ej::viewmodel
{

/// The page of counts behind History: the number of errors of each type over the last 7 days, the last 30 days or all
/// days, the open log included. A row for each type that has an error in the range, the most frequent first, with the
/// name the type has now, or the name in the log for a type that is not in the setup.
///
/// Nothing is stored: `refresh`, which the page calls when it opens, reads the logs again. The rows of the last read
/// stay until the new ones are complete, so the list never shows a part of a count.
///
/// The references are not owned; all must outlive the model. GUI thread only.
class ErrorCountsModel : public QAbstractListModel
{
    Q_OBJECT
    /// 0 the last 7 days, 1 the last 30 days, 2 all days. Setting it reads the logs again.
    Q_PROPERTY(int range READ range WRITE set_range NOTIFY rangeChanged)
    Q_PROPERTY(bool loading READ loading NOTIFY loadingChanged)
    /// The last read failed; the rows are those of the read before it.
    Q_PROPERTY(bool failed READ failed NOTIFY loadingChanged)
    /// "24 errors", and "1 to 7 Nov 2026, with today’s log" under it. Empty until the first read has ended.
    Q_PROPERTY(QString totalText READ total_text NOTIFY countsChanged)
    Q_PROPERTY(QString daysText READ days_text NOTIFY countsChanged)

public:
    /// QML role names: typeId, name, count, colourSlot.
    enum Role
    {
        TYPE_ID = Qt::UserRole + 1,
        NAME,
        COUNT,
        COLOUR_SLOT
    };
    Q_ENUM(Role)

    ErrorCountsModel(const Environment& environment, StorageGateway& gateway, const ConfigurationSource& configuration,
                     QObject* parent = nullptr);

    [[nodiscard]] int range() const noexcept
    {
        return static_cast<int>(m_Range);
    }
    void set_range(int range);
    [[nodiscard]] bool loading() const noexcept
    {
        return m_Loading;
    }
    [[nodiscard]] bool failed() const noexcept
    {
        return m_Failed;
    }
    [[nodiscard]] QString total_text() const
    {
        return m_TotalText;
    }
    [[nodiscard]] QString days_text() const
    {
        return m_DaysText;
    }

    [[nodiscard]] int rowCount(const QModelIndex& parent = QModelIndex()) const override;
    [[nodiscard]] QVariant data(const QModelIndex& index, int role = Qt::DisplayRole) const override;
    [[nodiscard]] QHash<int, QByteArray> roleNames() const override;

    /// Reads the logs of the range. A read under way is dropped.
    Q_INVOKABLE void refresh();

signals:
    void rangeChanged();
    void loadingChanged();
    void countsChanged();

private:
    struct Row
    {
        QString m_TypeId;
        QString m_Name;
        int m_Count = 0;
        int m_ColourSlot = 0;
    };

    void list_arrived(const Result<std::vector<LogSummary>, StorageError>& result);
    void read_finished(bool ok, const QString& days);
    void set_state(bool loading, bool failed);

    Environment m_Environment;
    StorageGateway& m_Gateway;
    const ConfigurationSource& m_Configuration;
    LogRangeReader m_Reader;

    CountRange m_Range = CountRange::LAST_7_DAYS;
    std::uint64_t m_Serial = 0; // a list that arrives after a newer request is dropped
    ErrorCounts m_Counts;
    std::vector<Row> m_Rows;
    QString m_TotalText;
    QString m_DaysText;
    bool m_Loading = false;
    bool m_Failed = false;
};

} // namespace ej::viewmodel

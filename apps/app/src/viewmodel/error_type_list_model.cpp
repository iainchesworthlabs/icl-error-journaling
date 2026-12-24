// SPDX-License-Identifier: GPL-3.0-or-later
#include "viewmodel/error_type_list_model.hpp"

#include "viewmodel/board_model.hpp"

#include <algorithm>
#include <cstddef>
#include <utility>
#include <vector>

namespace ej::viewmodel
{

QVariant ErrorTypeListModel::data(const QModelIndex& index, int role) const
{
    const ErrorTypeRow* row = row_at(index);
    if (row == nullptr)
    {
        return {};
    }
    switch (role)
    {
    case TYPE_ID:
        return QString::fromStdString(row->m_Id.format());
    case NAME:
    case Qt::DisplayRole:
        return row->m_Name;
    case COLOUR_SLOT:
        return row->m_ColourSlot;
    case BOARD_POSITION:
        return row->m_BoardPosition;
    case ON_BOARD:
        return row->m_BoardPosition != 0;
    case COLOUR_NAME:
        return tile_colour_name(row->m_ColourSlot);
    default:
        return {};
    }
}

QHash<int, QByteArray> ErrorTypeListModel::roleNames() const
{
    return {{TYPE_ID, "typeId"},         {NAME, "name"},
            {COLOUR_SLOT, "colourSlot"}, {BOARD_POSITION, "boardPosition"},
            {ON_BOARD, "onBoard"},       {COLOUR_NAME, "colourName"}};
}

void ErrorTypeListModel::refresh(const Configuration& configuration, const std::optional<LocationId>& at)
{
    const BoardLayout layout = board_layout(configuration, at);
    std::vector<ErrorTypeRow> rows;
    for (std::size_t i = 0; i < configuration.m_ErrorTypes.size(); ++i)
    {
        const ErrorType& type = configuration.m_ErrorTypes[i];
        if (!type.m_Retired)
        {
            const auto place = std::ranges::find(layout, std::optional<std::size_t>(i));
            rows.push_back({type.m_Id, QString::fromStdString(type.m_Name), tile_colour_slot(i),
                            place == layout.end() ? 0 : static_cast<int>(place - layout.begin()) + 1});
        }
    }
    replace_rows(std::move(rows));
}

} // namespace ej::viewmodel

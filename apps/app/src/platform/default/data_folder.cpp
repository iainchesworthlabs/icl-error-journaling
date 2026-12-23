// SPDX-License-Identifier: GPL-3.0-or-later
#include "data_folder.hpp"

#include <QStandardPaths>

namespace ej::app
{

QString default_data_folder()
{
    return QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
}

} // namespace ej::app

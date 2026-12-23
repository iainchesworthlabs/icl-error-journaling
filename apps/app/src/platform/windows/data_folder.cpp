// SPDX-License-Identifier: GPL-3.0-or-later
#include "data_folder.hpp"

#include <QStandardPaths>

namespace ej::app
{

// %LOCALAPPDATA% and not the roaming %APPDATA%, which is Qt's AppDataLocation: Windows can copy a roaming profile
// between computers at sign-in and sign-out, and the journal allows one writer only.
QString default_data_folder()
{
    return QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation);
}

} // namespace ej::app

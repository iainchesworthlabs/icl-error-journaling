// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <QString>

namespace ej::app
{

// The folder the store and the small settings files are kept in when `--data-dir` does not name another. Defined once
// for Windows (src/platform/windows) and once for every other system (src/platform/default); CMake picks the file.
[[nodiscard]] QString default_data_folder();

} // namespace ej::app

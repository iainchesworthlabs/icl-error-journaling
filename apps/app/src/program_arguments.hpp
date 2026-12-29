// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <QStringList>

namespace ej::app
{

/// What QCoreApplication::arguments() gives, before there is an application object. Defined once for Windows
/// (src/platform/windows), where `argv` cannot hold every file name, and once for every other system
/// (src/platform/default); CMake picks the file.
[[nodiscard]] QStringList program_arguments(int argc, char* argv[]);

} // namespace ej::app

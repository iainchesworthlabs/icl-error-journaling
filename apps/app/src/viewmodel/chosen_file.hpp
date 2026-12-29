// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <QByteArrayView>
#include <QString>

namespace ej::viewmodel
{

/// Writes `content` to the file that the person chose in a save dialog, without a temporary file beside it. For when
/// that temporary file (QSaveFile's) cannot be made: the sandbox of the Mac App Store gives the application the chosen
/// file and nothing else in its folder. False when the file cannot be written; a file that was not there before is then
/// removed again.
[[nodiscard]] bool write_in_place(const QString& path, QByteArrayView content);

} // namespace ej::viewmodel

// SPDX-License-Identifier: GPL-3.0-or-later
#include "viewmodel/chosen_file.hpp"

#include <QFile>

namespace ej::viewmodel
{

bool write_in_place(const QString& path, QByteArrayView content)
{
    QFile file(path);
    const bool was_there = file.exists();
    if (!file.open(QIODevice::WriteOnly))
    {
        return false;
    }
    const bool written = file.write(content.data(), content.size()) == content.size() && file.flush();
    file.close();
    if (written && file.error() == QFileDevice::NoError)
    {
        return true;
    }
    if (!was_there)
    {
        file.remove();
    }
    return false;
}

} // namespace ej::viewmodel

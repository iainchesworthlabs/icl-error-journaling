// SPDX-License-Identifier: GPL-3.0-or-later
#include "program_arguments.hpp"

namespace ej::app
{

QStringList program_arguments(int argc, char* argv[])
{
    QStringList arguments;
    arguments.reserve(argc);
    for (int index = 0; index < argc; ++index)
    {
        arguments.append(QString::fromLocal8Bit(argv[index]));
    }
    return arguments;
}

} // namespace ej::app

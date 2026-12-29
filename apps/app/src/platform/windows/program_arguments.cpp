// SPDX-License-Identifier: GPL-3.0-or-later
#include "program_arguments.hpp"

#include <shellapi.h>
#include <windows.h>

namespace ej::app
{

QStringList program_arguments(int argc, char* argv[])
{
    // The arguments of main() are in the code page of the system, which loses the letters that it does not have.
    static_cast<void>(argc);
    static_cast<void>(argv);
    QStringList arguments;
    int count = 0;
    wchar_t** const words = ::CommandLineToArgvW(::GetCommandLineW(), &count);
    if (words == nullptr)
    {
        return arguments;
    }
    arguments.reserve(count);
    for (int index = 0; index < count; ++index)
    {
        arguments.append(QString::fromWCharArray(words[index]));
    }
    ::LocalFree(words);
    return arguments;
}

} // namespace ej::app

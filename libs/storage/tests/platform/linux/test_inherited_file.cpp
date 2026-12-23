// SPDX-License-Identifier: GPL-3.0-or-later
#include "../../temp_dir.hpp"
#include "platform/durable_sync.hpp"

#include <catch2/catch_test_macros.hpp>
#include <fcntl.h>

#include <cstdio>

using namespace ej;
using namespace ej::test;

TEST_CASE("A program that the application starts does not inherit a journal file and its lock", "[platform-files]")
{
    TempDir dir;
    const auto file = platform::open_for_append(dir.path() / "journal.jsonl");
    REQUIRE(file.has_value());
    CHECK((::fcntl(::fileno(file->get()), F_GETFD) & FD_CLOEXEC) != 0);
}

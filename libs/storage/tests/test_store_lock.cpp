// SPDX-License-Identifier: GPL-3.0-or-later
#include "error_journaling/store_lock.hpp"
#include "temp_dir.hpp"

#include <catch2/catch_test_macros.hpp>

#include <fstream>
#include <optional>
#include <utility>

using namespace ej;
using namespace ej::test;

TEST_CASE("One copy holds a store, and the next gets it when the first lets go", "[store-lock]")
{
    TempDir dir;
    const StorageLocation location(dir.path() / "store");

    auto first = StoreLock::take(location);
    REQUIRE(first.has_value());

    const auto second = StoreLock::take(location);
    REQUIRE_FALSE(second.has_value());
    CHECK(second.error().m_Kind == StorageErrorKind::LOCKED);

    std::optional<StoreLock> moved(std::move(*first));
    CHECK_FALSE(StoreLock::take(location).has_value());
    moved.reset();
    CHECK(StoreLock::take(location).has_value());
}

TEST_CASE("Two stores have locks of their own", "[store-lock]")
{
    TempDir dir;
    const auto one = StoreLock::take(StorageLocation(dir.path() / "one"));
    const auto two = StoreLock::take(StorageLocation(dir.path() / "two"));
    CHECK(one.has_value());
    CHECK(two.has_value());
}

TEST_CASE("A lock file left behind by a crash holds nothing", "[store-lock]")
{
    TempDir dir;
    const StorageLocation location(dir.path());
    std::ofstream(location.lock_path()) << "left behind";
    CHECK(StoreLock::take(location).has_value());
}

TEST_CASE("A store whose folder cannot be made is not called locked", "[store-lock]")
{
    TempDir dir;
    std::ofstream(dir.path() / "in-the-way") << "a file where the store should be";
    const auto lock = StoreLock::take(StorageLocation(dir.path() / "in-the-way" / "store"));
    REQUIRE_FALSE(lock.has_value());
    CHECK(lock.error().m_Kind != StorageErrorKind::LOCKED);
}

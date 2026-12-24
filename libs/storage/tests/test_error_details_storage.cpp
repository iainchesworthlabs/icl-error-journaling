// SPDX-License-Identifier: GPL-3.0-or-later
//
// The details of an error in the real store: the column and the journal hold the same text, the journal alone brings
// them back, and a database from the build before the column existed migrates with every entry in it intact.
#include "recovery_fixture.hpp"

using namespace ej;
using namespace ej::test;

namespace
{

constexpr std::uint64_t LOG = 1;
const ErrorDetails TWO = {{"Expected", "task 2"}, {"Actual", "task 3"}};

Entry detailed(std::uint64_t number, std::int64_t minute)
{
    Entry entry = sample_error(number, minute);
    std::get<ErrorEntry>(entry.m_Body).m_Details = TWO;
    return entry;
}

ErrorDetails details_of(const StoredLog& log, std::uint64_t number)
{
    return std::get<ErrorEntry>(log.m_Log.find(entry_id(number))->m_Body).m_Details;
}

void write_log(const std::filesystem::path& root)
{
    OpenStore store(root);
    REQUIRE(store.repo().create_log(log_id(LOG), sample_header()).has_value());
    REQUIRE(store.repo().add_entry(log_id(LOG), detailed(1, 5)).has_value());
    REQUIRE(store.repo().add_entry(log_id(LOG), sample_error(2, 6)).has_value());
}

} // namespace

TEST_CASE("Details are stored in the database and the journal, and no details leave no trace", "[details][sqlite]")
{
    TempDir dir;
    write_log(dir.path());
    {
        RawDb raw(dir.path() / "ej.db");
        CHECK(raw.scalar(QStringLiteral("SELECT details FROM error_entry WHERE details IS NOT NULL"))
                  .toString()
                  .toStdString() == "Expected\ttask 2\nActual\ttask 3");
        CHECK(raw.scalar(QStringLiteral("SELECT count(*) FROM error_entry WHERE details IS NULL")).toInt() == 1);
    }
    const std::string journal = read_bytes(journal_of(dir.path(), log_id(LOG)));
    const auto first = journal.find("\"details\"");
    REQUIRE(first != std::string::npos);
    CHECK(journal.find("\"details\"", first + 1) == std::string::npos);
}

TEST_CASE("Details come back from the journal when the database is lost", "[details][recovery][corruption]")
{
    TempDir dir;
    write_log(dir.path());
    for (const char* name : {"ej.db", "ej.db-wal", "ej.db-shm"})
    {
        std::filesystem::remove(dir.path() / name);
    }
    REQUIRE(recover(StorageLocation(dir.path())).has_value());
    OpenStore store(dir.path());
    const auto log = store.repo().load_log(log_id(LOG)).value();
    CHECK(log.m_Log.entries().size() == 2);
    CHECK(details_of(log, 1) == TWO);
    CHECK(details_of(log, 2).empty());
}

TEST_CASE("A database from before details migrates and keeps its entries", "[details][sqlite][migration]")
{
    TempDir dir;
    {
        OpenStore store(dir.path());
        REQUIRE(store.repo().create_log(log_id(LOG), sample_header()).has_value());
        REQUIRE(store.repo().add_entry(log_id(LOG), sample_error(1, 5, "Wrong Response", "kept")).has_value());
    }
    {
        // The database as the schema 5 build left it.
        RawDb raw(dir.path() / "ej.db");
        REQUIRE(raw.exec(QStringLiteral("ALTER TABLE error_entry DROP COLUMN details")));
        REQUIRE(raw.exec(QStringLiteral("PRAGMA user_version=5")));
    }
    const std::string journal = read_bytes(journal_of(dir.path(), log_id(LOG)));
    REQUIRE(recover(StorageLocation(dir.path())).has_value());
    CHECK(read_bytes(journal_of(dir.path(), log_id(LOG))) == journal);

    OpenStore store(dir.path());
    const auto log = store.repo().load_log(log_id(LOG)).value();
    REQUIRE(log.m_Log.entries().size() == 1);
    CHECK(std::get<ErrorEntry>(log.m_Log.find(entry_id(1))->m_Body).m_AttachedNote == "kept");
    CHECK(details_of(log, 1).empty());
    REQUIRE(store.repo().add_entry(log_id(LOG), detailed(2, 6)).has_value());
    CHECK(details_of(store.repo().load_log(log_id(LOG)).value(), 2) == TWO);
}

// SPDX-License-Identifier: GPL-3.0-or-later
#include "error_journaling/csv_export.hpp"
#include "support/fake_platform.hpp"
#include "support/range_rig.hpp"
#include "support/recording_repository.hpp"
#include "viewmodel/csv_export_model.hpp"

#include <catch2/catch_test_macros.hpp>

#include <QSignalSpy>
#include <QTemporaryDir>
#include <memory>
#include <string>

using namespace ej;
using namespace ej::test;
using ej::bridge::ShareOutcome;
using viewmodel::CsvExportModel;

namespace
{

struct Fixture : RangeRig
{
    explicit Fixture(bool with_logs = true)
    {
        if (with_logs)
        {
            add(2025, 11, 7, {"Timed Out"});
            add(2026, 10, 31, {"Stopped Responding"});
            morning = add(2026, 11, 7, {"Wrong Response", "Timed Out"});
            add(2026, 11, 7, {"Wrong Response"}, true);
        }
        model = std::make_unique<CsvExportModel>(m_World.environment(), m_Gateway, m_Configuration, platform, true,
                                                 directory.path());
        model->refresh();
        m_Gateway.run_all();
    }

    /// The text of the one file that was written.
    [[nodiscard]] std::string file()
    {
        const auto& files = m_Storage.config().files();
        REQUIRE(files.size() == 1);
        return files.begin()->second;
    }

    FakePlatform platform;
    QTemporaryDir directory;
    LogId morning;
    std::unique_ptr<CsvExportModel> model;
};

} // namespace

TEST_CASE("The range starts at 30 days and says what is in it", "[viewmodel][csv_export][unit]")
{
    Fixture fixture;
    CsvExportModel& model = *fixture.model;
    CHECK(model.range() == CsvExportModel::LAST_30_DAYS);
    CHECK(model.from_text() == QStringLiteral("9 Oct 2026"));
    CHECK(model.to_text() == QStringLiteral("7 Nov 2026"));
    CHECK(model.summary_text() == QStringLiteral("3 logs, 4 entries. Today’s log is in the file."));
    CHECK(model.ready());

    model.set_range(CsvExportModel::LAST_7_DAYS);
    CHECK(model.from_date() == QStringLiteral("2026-11-01"));
    CHECK(model.summary_text() == QStringLiteral("2 logs, 3 entries. Today’s log is in the file."));

    model.set_range(CsvExportModel::ALL);
    CHECK(model.from_date() == QStringLiteral("2025-11-07"));
    CHECK(model.first_date() == model.from_date());
    CHECK(model.last_date() == QStringLiteral("2026-11-07"));
    CHECK(model.summary_text() == QStringLiteral("4 logs, 5 entries. Today’s log is in the file."));
}

TEST_CASE("The two dates stay in order and in the days that can have a log", "[viewmodel][csv_export][unit]")
{
    Fixture fixture;
    CsvExportModel& model = *fixture.model;

    model.set_to_date(QStringLiteral("2026-10-31"));
    CHECK(model.range() == CsvExportModel::CUSTOM);
    CHECK(model.from_date() == QStringLiteral("2026-10-09"));
    CHECK(model.summary_text() == QStringLiteral("1 log, 1 entry."));

    model.set_to_date(QStringLiteral("2026-10-01"));
    CHECK(model.from_date() == QStringLiteral("2026-10-01"));
    CHECK(model.summary_text() == QStringLiteral("There are no logs on these days."));
    CHECK_FALSE(model.ready());

    model.set_from_date(QStringLiteral("2027-01-01"));
    CHECK(model.from_date() == QStringLiteral("2026-11-07"));
    CHECK(model.to_date() == QStringLiteral("2026-11-07"));

    model.set_from_date(QStringLiteral("2020-01-01"));
    CHECK(model.from_date() == QStringLiteral("2025-11-07"));
    model.set_from_date(QStringLiteral("not a date"));
    CHECK(model.from_date() == QStringLiteral("2025-11-07"));

    // The dates that the person set stay when the page opens again.
    model.refresh();
    fixture.m_Gateway.run_all();
    CHECK(model.range() == CsvExportModel::CUSTOM);
    CHECK(model.from_date() == QStringLiteral("2025-11-07"));
}

TEST_CASE("The file has the rows of each log, oldest first, and goes to the share sheet",
          "[viewmodel][csv_export][unit]")
{
    Fixture fixture;
    CsvExportModel& model = *fixture.model;
    fixture.platform.hold_completion();
    QSignalSpy finished(&model, &CsvExportModel::exportFinished);

    model.setAnchor(10, 20, 30, 40);
    model.exportFile();
    CHECK(model.exporting());
    CHECK_FALSE(model.ready());
    model.set_range(CsvExportModel::ALL); // does not change the file that is being made
    model.exportFile();                   // one at a time
    fixture.m_Gateway.run_all();

    REQUIRE(fixture.platform.sheets_presented() == 1);
    const std::string path = fixture.platform.shared_files().at(0);
    CHECK(path == (fixture.directory.path() + "/field-test-2026-10-09-to-2026-11-07.csv").toStdString());
    REQUIRE(fixture.platform.anchors().at(0).has_value());
    CHECK(fixture.platform.anchors().at(0)->m_X == 10);

    const std::string text = fixture.file();
    CHECK(text.starts_with(csv_header()));
    CHECK(std::ranges::count(text, '\n') == 5); // the names of the columns and four entries
    const auto october = text.find("2026-10-31,");
    const auto november = text.find("2026-11-07,");
    REQUIRE(october != std::string::npos);
    REQUIRE(november != std::string::npos);
    CHECK(october < november);

    CHECK(finished.count() == 0);
    REQUIRE(fixture.platform.complete_share_sheet(ShareOutcome::SHARED));
    REQUIRE(finished.count() == 1);
    CHECK(finished.at(0).at(0).toString() == QStringLiteral("shared"));
    CHECK(model.ready());

    // The export does not say that the log of a day has been sent.
    const auto logs = fixture.m_Storage.memory().list_logs();
    REQUIRE(logs);
    CHECK(std::ranges::none_of(*logs, [](const LogSummary& log) { return log.m_LastSharedUtc.has_value(); }));
}

TEST_CASE("The file of one day has one date in its name", "[viewmodel][csv_export][unit]")
{
    Fixture fixture;
    fixture.model->set_from_date(QStringLiteral("2026-11-07"));
    fixture.model->exportFile();
    fixture.m_Gateway.run_all();
    CHECK(fixture.platform.shared_files().at(0).ends_with("/field-test-2026-11-07.csv"));
    CHECK_FALSE(fixture.model->exporting());
}

TEST_CASE("An export that fails shares nothing", "[viewmodel][csv_export][unit]")
{
    Fixture fixture;
    QSignalSpy finished(fixture.model.get(), &CsvExportModel::exportFinished);
    SECTION("a log cannot be read")
    {
        fixture.m_Storage.repository().fail_next(RepositoryOp::LOAD_LOG);
    }
    SECTION("the file cannot be written")
    {
        fixture.m_Storage.config().fail_next_write_file(StorageError{});
    }
    fixture.model->exportFile();
    fixture.m_Gateway.run_all();
    REQUIRE(finished.count() == 1);
    CHECK(finished.at(0).at(0).toString() == QStringLiteral("failed"));
    CHECK(fixture.platform.sheets_presented() == 0);
    CHECK(fixture.model->ready());
}

TEST_CASE("With no logs there is nothing to export", "[viewmodel][csv_export][unit]")
{
    Fixture fixture(false);
    CHECK(fixture.model->from_date() == QStringLiteral("2026-10-09"));
    CHECK(fixture.model->summary_text() == QStringLiteral("There are no logs on these days."));
    CHECK_FALSE(fixture.model->ready());
    fixture.model->exportFile();
    fixture.m_Gateway.run_all();
    CHECK(fixture.platform.sheets_presented() == 0);
}

TEST_CASE("A list of logs that cannot be read is reported", "[viewmodel][csv_export][unit]")
{
    Fixture fixture;
    QSignalSpy failed(fixture.model.get(), &CsvExportModel::refreshFailed);
    fixture.m_Storage.repository().fail_next(RepositoryOp::LIST_LOGS);
    fixture.model->refresh();
    fixture.m_Gateway.run_all();
    CHECK(failed.count() == 1);
    CHECK(fixture.model->ready());
}

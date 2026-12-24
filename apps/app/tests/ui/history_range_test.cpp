// SPDX-License-Identifier: GPL-3.0-or-later
// The pages over several days behind History: history.counts and history.csv. The rest of the screen is in
// history_test.cpp.
#include "history_test_support.hpp"
#include "rig/ui_checks.hpp"
#include "rig/ui_rig.hpp"

#include <catch2/catch_test_macros.hpp>

#include <QMetaObject>
#include <QQuickItem>
#include <QStringList>
#include <chrono>

using namespace ej;
using namespace ej::ui;
using namespace ej::ui::history;
using ej::bridge::ShareOutcome;
using ej::test::RepositoryOp;
using namespace std::chrono_literals;

namespace
{

struct Screen
{
    explicit Screen(bool names = false, bool share_available = true, bool with_logs = true)
        : m_World(share_available, with_logs)
    {
        m_Rig.attach(m_World.clock());
        m_Rig.attach(m_World.gateway());
        m_History = m_Rig.load(QStringLiteral("History"), m_World.properties_with_tools(names));
        INFO(m_Rig.errors().toStdString());
        REQUIRE(m_History != nullptr);
        QMetaObject::invokeMethod(m_History, "shown");
        wait();
    }

    void wait()
    {
        m_Rig.settle();
        m_Rig.advance(600ms);
    }

    [[nodiscard]] QQuickItem* required(const char* name, QQuickItem* from = nullptr)
    {
        return review::require_in(m_Rig, QString::fromLatin1(name), from);
    }

    [[nodiscard]] bool visible(const char* name)
    {
        QQuickItem* item = find_in(m_Rig, QString::fromLatin1(name));
        return item != nullptr && item->isVisible() && m_Rig.geometry(item).height() > 0;
    }

    [[nodiscard]] QString text(const char* name, QQuickItem* from = nullptr)
    {
        return text_in(m_Rig, QString::fromLatin1(name), from);
    }

    void tap(QQuickItem* item)
    {
        m_Rig.tap(item);
        wait();
    }
    void tap(const char* name)
    {
        tap(required(name));
    }

    void choose_range(const char* control, std::size_t index)
    {
        const auto segments = all_named(m_Rig, QStringLiteral("segment"), required(control));
        REQUIRE(segments.size() == 3);
        tap(segments[index]);
    }

    /// The label of a row of the page: "7 Nov 2026".
    [[nodiscard]] QString value(const char* row)
    {
        return text("rowValue", required(row));
    }

    [[nodiscard]] QStringList counts()
    {
        QStringList out;
        for (QQuickItem* row : all_named(m_Rig, QStringLiteral("countRow")))
        {
            out.push_back(text("countName", row) + QLatin1Char(' ') + text("countNumber", row));
        }
        return out;
    }

    HistoryWorld m_World;
    UiRig m_Rig;
    QQuickItem* m_History = nullptr;
};

} // namespace

TEST_CASE("history.tools: the two rows are above the logs, and only where there is something for them",
          "[ui][history][history_range]")
{
    SECTION("with logs")
    {
        Screen s;
        CHECK(s.visible("historyCounts"));
        CHECK(s.visible("historyCsv"));
        CHECK(s.m_Rig.geometry(s.required("historyTools")).top() >
              s.m_Rig.geometry(s.required("historySubtitle")).bottom());
        expect_clean(check_everything(s.m_Rig));
    }
    SECTION("no logs")
    {
        Screen s(false, true, false);
        CHECK_FALSE(s.visible("historyCounts"));
        CHECK_FALSE(s.visible("historyCsv"));
    }
    SECTION("a platform that cannot share has no export")
    {
        Screen s(false, false);
        CHECK(s.visible("historyCounts"));
        CHECK_FALSE(s.visible("historyCsv"));
    }
}

TEST_CASE("history.counts: the page counts the errors of the range, with today's log", "[ui][history][history_range]")
{
    Screen s;
    s.tap("historyCounts");
    REQUIRE(s.visible("errorCountsPage"));
    // It is not the review of a past log, whose Undo toast the shell shows.
    CHECK_FALSE(s.m_History->property("reviewShown").toBool());

    // 6 and 7 November and the open log of the 8th: eight entries, one of them a note and one a change of version.
    CHECK(s.text("countsTotal") == QStringLiteral("7 errors"));
    CHECK(s.text("countsDays") == QStringLiteral("2 to 8 Nov 2026, with today’s log"));
    const QStringList week = s.counts();
    REQUIRE(week.size() == 4);
    CHECK(week.at(0) == QStringLiteral("Wrong Response 4"));

    s.choose_range("countsRange", 2);
    CHECK(s.text("countsTotal") == QStringLiteral("9 errors"));
    CHECK(s.counts().at(0) == QStringLiteral("Wrong Response 6"));
    expect_clean(check_everything(s.m_Rig));
    s.m_Rig.set_dark(true);
    expect_clean(check_everything(s.m_Rig));

    s.tap("navLeading");
    CHECK_FALSE(s.visible("errorCountsPage"));
    CHECK(s.visible("historyCounts"));
}

TEST_CASE("history.counts: a read that fails says so", "[ui][history][history_range]")
{
    Screen s;
    s.m_World.storage().repository().fail_next(RepositoryOp::LIST_LOGS);
    s.tap("historyCounts");
    CHECK(s.visible("countsFailed"));
}

TEST_CASE("history.csv: the page says what is in the file and shares it", "[ui][history][history_range]")
{
    Screen s;
    s.m_World.platform().hold_completion();
    s.tap("historyCsv");
    REQUIRE(s.visible("csvExportPage"));
    CHECK(s.value("csvFrom") == QStringLiteral("10 Oct 2026"));
    CHECK(s.value("csvTo") == QStringLiteral("8 Nov 2026"));
    CHECK(s.m_World.csv().summary_text() == QStringLiteral("4 logs, 9 entries. Today’s log is in the file."));
    CHECK_FALSE(s.visible("csvNames")); // the Observations board is off
    expect_clean(check_everything(s.m_Rig));

    s.tap("csvShare");
    REQUIRE(s.m_World.platform().sheets_presented() == 1);
    CHECK(s.m_World.platform().shared_files().at(0).ends_with("/field-test-2026-10-10-to-2026-11-08.csv"));
    // An iPad shows the sheet as a popover at the button.
    REQUIRE(s.m_World.platform().anchors().at(0).has_value());
    CHECK(s.m_World.platform().anchors().at(0)->m_Y == s.m_Rig.geometry(s.required("csvShare")).top());
    CHECK_FALSE(s.required("csvShare")->isEnabled());

    REQUIRE(s.m_World.platform().complete_share_sheet(ShareOutcome::CANCELLED));
    s.wait();
    CHECK(s.required("csvShare")->isEnabled());
    CHECK_FALSE(s.visible("csvFailed"));
}

TEST_CASE("history.csv: an export that fails says so", "[ui][history][history_range]")
{
    Screen s;
    s.tap("historyCsv");
    s.m_World.storage().repository().fail_next(RepositoryOp::LOAD_LOG);
    s.tap("csvShare");
    CHECK(s.visible("csvFailed"));
    CHECK(s.m_World.platform().sheets_presented() == 0);
}

TEST_CASE("history.csv: a date is set in a sheet, and Cancel leaves it", "[ui][history][history_range]")
{
    Screen s;
    s.tap("historyCsv");
    s.tap("csvTo");
    QQuickItem* sheet = s.required("exportDateSheet");
    REQUIRE(sheet->property("isOpen").toBool());
    expect_clean(check_everything(s.m_Rig));

    const auto turn_day_back = [&] { QMetaObject::invokeMethod(s.required("Day", sheet), "step", Q_ARG(int, -1)); };

    turn_day_back();
    s.tap(s.required("navLeading", sheet));
    CHECK_FALSE(sheet->property("isOpen").toBool());
    CHECK(s.value("csvTo") == QStringLiteral("8 Nov 2026"));

    s.tap("csvTo");
    turn_day_back();
    s.tap(s.required("navTrailing", sheet));
    CHECK(s.value("csvTo") == QStringLiteral("7 Nov 2026"));
    CHECK(s.m_World.csv().range() == viewmodel::CsvExportModel::CUSTOM);

    s.tap("csvFrom");
    CHECK(sheet->property("picked").toString() == QStringLiteral("2026-10-10"));
}

TEST_CASE("history.csv: with the Observations board on, the names of people can be set", "[ui][history][history_range]")
{
    Screen s(true);
    s.tap("historyCsv");
    CHECK(s.value("csvNames") == QStringLiteral("Initials"));
    s.tap("csvNames");
    s.tap("settingsNamesFull");
    s.tap(find_in(s.m_Rig, QStringLiteral("navLeading"),
                  s.m_History->property("stack").value<QQuickItem*>()->property("currentItem").value<QQuickItem*>()));
    CHECK(s.value("csvNames") == QStringLiteral("Full name"));
}

TEST_CASE("history.tools: leaving the tab goes back to the list", "[ui][history][history_range]")
{
    Screen s;
    s.tap("historyCsv");
    QMetaObject::invokeMethod(s.m_History, "hidden");
    s.wait();
    CHECK_FALSE(s.visible("csvExportPage"));
}

// SPDX-License-Identifier: GPL-3.0-or-later
// DateTumbler: date_tumbler.values, its voiceover and cross-cutting checks. The columns themselves are TimeTumbler's.
#include "input_components_support.hpp"
#include "rig/ui_checks.hpp"
#include "rig/ui_rig.hpp"

#include <catch2/catch_test_macros.hpp>

#include <QAccessible>
#include <QQuickItem>
#include <QSignalSpy>

using namespace ej::ui;
using namespace ej::ui::input;

namespace
{

constexpr auto SHEET = R"(
    property string date: "2026-10-31"
    DateTumbler {
        objectName: "tumbler"
        x: Theme.space.screenMargin
        y: 100
        width: host.width - 2 * Theme.space.screenMargin
        firstYear: 2024
        lastYear: 2026
        date: host.date
        onDateEdited: date => host.date = date
    })";

struct Fixture
{
    Fixture()
    {
        REQUIRE(load_host(rig, QString::fromUtf8(SHEET)) != nullptr);
        INFO(rig.errors().toStdString());
        tumbler = rig.find(QStringLiteral("tumbler"));
        day = rig.find(QStringLiteral("Day"));
        month = rig.find(QStringLiteral("Month"));
        year = rig.find(QStringLiteral("Year"));
        REQUIRE(tumbler != nullptr);
        REQUIRE(day != nullptr);
        REQUIRE(month != nullptr);
        REQUIRE(year != nullptr);
    }

    static QString value(QQuickItem* column)
    {
        return require_interface(column)->text(QAccessible::Description);
    }

    [[nodiscard]] QString date()
    {
        return require_root(rig)->property("date").toString();
    }

    static void adjust(QQuickItem* column, int delta)
    {
        QAccessibleActionInterface* actions = require_interface(column)->actionInterface();
        REQUIRE(actions != nullptr);
        actions->doAction(delta > 0 ? QAccessibleActionInterface::increaseAction()
                                    : QAccessibleActionInterface::decreaseAction());
    }

    UiRig rig;
    QQuickItem* tumbler = nullptr;
    QQuickItem* day = nullptr;
    QQuickItem* month = nullptr;
    QQuickItem* year = nullptr;
};

} // namespace

TEST_CASE("date_tumbler.values: the columns show the date and report each change once", "[ui][date_tumbler]")
{
    Fixture f;
    QSignalSpy edited(f.tumbler, SIGNAL(dateEdited(QString)));
    CHECK(f.value(f.day) == QStringLiteral("31"));
    CHECK(f.value(f.month) == QStringLiteral("Oct"));
    CHECK(f.value(f.year) == QStringLiteral("2026"));

    f.adjust(f.day, -1);
    CHECK(f.date() == QStringLiteral("2026-10-30"));
    CHECK(edited.count() == 1);

    // A date from outside moves the columns and is not reported.
    require_root(f.rig)->setProperty("date", QStringLiteral("2025-01-02"));
    CHECK(f.value(f.day) == QStringLiteral("2"));
    CHECK(f.value(f.month) == QStringLiteral("Jan"));
    CHECK(f.value(f.year) == QStringLiteral("2025"));
    CHECK(edited.count() == 1);
}

TEST_CASE("date_tumbler.values: the days are those of the month", "[ui][date_tumbler]")
{
    Fixture f;
    QSignalSpy edited(f.tumbler, SIGNAL(dateEdited(QString)));
    f.adjust(f.month, +1); // from 31 October
    CHECK(f.date() == QStringLiteral("2026-11-30"));
    CHECK(f.value(f.day) == QStringLiteral("30"));
    CHECK(edited.count() == 1);

    // A leap day, and the year after it.
    require_root(f.rig)->setProperty("date", QStringLiteral("2024-02-29"));
    CHECK(f.value(f.day) == QStringLiteral("29"));
    f.adjust(f.year, +1);
    CHECK(f.date() == QStringLiteral("2025-02-28"));

    // The years end at the last one.
    f.adjust(f.year, +1);
    f.adjust(f.year, +1);
    CHECK(f.date() == QStringLiteral("2026-02-28"));
}

TEST_CASE("date_tumbler.cross_cutting: names, targets, order and text scale, in light, dark and with Reduce Motion",
          "[ui][date_tumbler]")
{
    Fixture f;
    CHECK(require_interface(f.tumbler)->text(QAccessible::Name) == QStringLiteral("Date"));
    expect_clean(check_everything(f.rig));
    f.rig.set_dark(true);
    expect_clean(check_everything(f.rig));
    f.rig.set_reduce_motion(true);
    expect_clean(check_motion_reduced(f.rig));
}

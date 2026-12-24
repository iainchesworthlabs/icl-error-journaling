// SPDX-License-Identifier: GPL-3.0-or-later
#include "desktop/day_turn.hpp"

#include <catch2/catch_test_macros.hpp>

#include <QKeyEvent>
#include <QTest>
#include <QWindow>
#include <chrono>

using namespace ej::desktop;
using namespace std::chrono_literals;

TEST_CASE("The day is checked once when the date changes, and not before", "[day-turn]")
{
    QDate date(2026, 11, 7);
    int looks = 0;
    int turned = 0;
    const DayTurn turn(
        [&]
        {
            ++looks;
            return date;
        },
        [&] { ++turned; }, 1ms);
    const auto look_twice = [&]
    {
        const int before = looks;
        REQUIRE(QTest::qWaitFor([&] { return looks >= before + 2; }));
    };

    look_twice();
    CHECK(turned == 0);

    date = QDate(2026, 11, 8);
    look_twice();
    look_twice();
    CHECK(turned == 1);

    // The computer was asleep for two days, or the person flew east.
    date = QDate(2026, 11, 10);
    look_twice();
    CHECK(turned == 2);

    // Back over the date line.
    date = QDate(2026, 11, 9);
    look_twice();
    CHECK(turned == 3);
}

TEST_CASE("A date that cannot be worked out is not a new day", "[day-turn]")
{
    QDate date(2026, 11, 7);
    int looks = 0;
    int turned = 0;
    const DayTurn turn(
        [&]
        {
            ++looks;
            return date;
        },
        [&] { ++turned; }, 1ms);

    date = QDate();
    REQUIRE(QTest::qWaitFor([&] { return looks >= 3; }));
    CHECK(turned == 0);

    date = QDate(2026, 11, 7);
    const int before = looks;
    REQUIRE(QTest::qWaitFor([&] { return looks >= before + 2; }));
    CHECK(turned == 0);
}

TEST_CASE("The new day waits until the person has stopped typing", "[day-turn]")
{
    QDate date(2026, 11, 7);
    int looks = 0;
    int turned = 0;
    const DayTurn turn(
        [&]
        {
            ++looks;
            return date;
        },
        [&] { ++turned; }, 1ms, 500ms);

    QWindow window;
    QKeyEvent key(QEvent::KeyPress, Qt::Key_A, Qt::NoModifier, QStringLiteral("a"));
    QCoreApplication::sendEvent(&window, &key);
    date = QDate(2026, 11, 8);
    const int before = looks;
    REQUIRE(QTest::qWaitFor([&] { return looks >= before + 2; }, 400));
    CHECK(turned == 0);
    CHECK(QTest::qWaitFor([&] { return turned == 1; }));
}

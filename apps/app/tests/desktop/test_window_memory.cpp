// SPDX-License-Identifier: GPL-3.0-or-later
#include "desktop/window_memory.hpp"

#include <catch2/catch_test_macros.hpp>

#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>
#include <chrono>

using namespace ej::desktop;
using namespace std::chrono_literals;

namespace
{

const QRect LAPTOP(0, 0, 1440, 860);
const QRect MONITOR(1440, -200, 2560, 1400);

QRect rect_of(const QVariantMap& properties)
{
    return {properties.value(QStringLiteral("x")).toInt(), properties.value(QStringLiteral("y")).toInt(),
            properties.value(QStringLiteral("width")).toInt(), properties.value(QStringLiteral("height")).toInt()};
}

} // namespace

TEST_CASE("A window opens where it was when that is on a screen", "[window-memory]")
{
    CHECK(usable_geometry(QRect(100, 50, 402, 760), {LAPTOP}) == QRect(100, 50, 402, 760));
    CHECK(usable_geometry(QRect(2000, -150, 402, 874), {LAPTOP, MONITOR}) == QRect(2000, -150, 402, 874));
    // Partly over the side, with enough of it to take hold of.
    CHECK(usable_geometry(QRect(-200, 50, 402, 760), {LAPTOP}) == QRect(-200, 50, 402, 760));
}

TEST_CASE("A window that would be out of reach opens in the usual place", "[window-memory]")
{
    CHECK_FALSE(usable_geometry(QRect(2000, -150, 402, 874), {LAPTOP}).has_value());
    CHECK_FALSE(usable_geometry(QRect(100, -40, 402, 760), {LAPTOP}).has_value());
    CHECK_FALSE(usable_geometry(QRect(-350, 50, 402, 760), {LAPTOP}).has_value());
    CHECK_FALSE(usable_geometry(QRect(), {LAPTOP}).has_value());
    CHECK_FALSE(usable_geometry(QRect(100, 50, 402, 760), {}).has_value());
}

TEST_CASE("A window is no larger than the screen it opens on", "[window-memory]")
{
    CHECK(usable_geometry(QRect(0, 0, 2000, 1300), {LAPTOP}) == QRect(0, 0, 1440, 860));
}

TEST_CASE("Nothing is asked of the window the first time", "[window-memory]")
{
    const QTemporaryDir folder;
    CHECK(WindowMemory(folder.filePath(QStringLiteral("window.ini"))).properties().isEmpty());
}

TEST_CASE("The size and place come back, and so does the maximised state", "[window-memory]")
{
    const QTemporaryDir folder;
    const QString file = folder.filePath(QStringLiteral("window.ini"));
    WindowMemory memory(file, 1ms);
    QWindow window;
    window.setGeometry(40, 60, 402, 600);
    window.show();
    memory.follow(window);

    window.setGeometry(50, 70, 500, 620);
    REQUIRE(QTest::qWaitFor([&] { return rect_of(WindowMemory(file).properties()) == QRect(50, 70, 500, 620); }));
    CHECK_FALSE(WindowMemory(file).properties().contains(QStringLiteral("visibility")));

    window.showMaximized();
    REQUIRE(QTest::qWaitFor([&] { return WindowMemory(file).properties().contains(QStringLiteral("visibility")); }));
    // The size to go back to is still the one from before.
    CHECK(rect_of(WindowMemory(file).properties()) == QRect(50, 70, 500, 620));
}

TEST_CASE("A window closed at once after it was moved is remembered", "[window-memory]")
{
    const QTemporaryDir folder;
    const QString file = folder.filePath(QStringLiteral("window.ini"));
    WindowMemory memory(file, 1h);
    QWindow window;
    window.setGeometry(40, 60, 402, 600);
    window.show();
    memory.follow(window);

    // The window has the new geometry at once, and says so when its events have been handled.
    const QSignalSpy resized(&window, &QWindow::heightChanged);
    window.setGeometry(90, 80, 420, 610);
    REQUIRE(QTest::qWaitFor([&] { return resized.count() == 1; }));
    CHECK(WindowMemory(file).properties().isEmpty());
    window.close();
    CHECK(rect_of(WindowMemory(file).properties()) == QRect(90, 80, 420, 610));
}

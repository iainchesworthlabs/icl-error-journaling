// SPDX-License-Identifier: GPL-3.0-or-later
#include "desktop/running_copy.hpp"

#include <catch2/catch_test_macros.hpp>

#include <QDir>
#include <QFile>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>
#include <atomic>
#include <chrono>
#include <memory>
#include <thread>

using namespace ej::desktop;
using namespace std::chrono_literals;

namespace
{

QString request_in(const QTemporaryDir& folder)
{
    return folder.filePath(QStringLiteral("requests/come-forward"));
}

} // namespace

TEST_CASE("The first copy has the data folder", "[running-copy]")
{
    const QTemporaryDir folder;
    RunningCopy copy(folder.path());
    CHECK(copy.claim() == Claim::FIRST);
}

TEST_CASE("A second copy hands over, and the window of the first comes back", "[running-copy]")
{
    const QTemporaryDir folder;
    RunningCopy first(folder.path());
    REQUIRE(first.claim() == Claim::FIRST);
    QWindow window;
    window.showMinimized();
    first.listen(window);
    const QSignalSpy requested(&first, &RunningCopy::requested);

    // The second copy is another process: it waits on a thread of its own while this one runs its event loop.
    std::atomic<int> outcome{-1};
    std::thread second([&] { outcome = static_cast<int>(RunningCopy(folder.path()).claim(20s)); });
    CHECK(QTest::qWaitFor([&] { return outcome != -1; }, 20'000));
    second.join();

    CHECK(outcome == static_cast<int>(Claim::HANDED_OVER));
    CHECK(requested.count() == 1);
    CHECK_FALSE(window.windowStates().testFlag(Qt::WindowMinimized));
    CHECK_FALSE(QFile::exists(request_in(folder)));
}

TEST_CASE("A second copy gives up when the first does not answer, and leaves no request behind", "[running-copy]")
{
    const QTemporaryDir folder;
    RunningCopy first(folder.path());
    REQUIRE(first.claim() == Claim::FIRST);

    CHECK(RunningCopy(folder.path()).claim(200ms) == Claim::NO_ANSWER);
    CHECK_FALSE(QFile::exists(request_in(folder)));
}

TEST_CASE("A copy started while the last one is ending takes its place", "[running-copy]")
{
    const QTemporaryDir folder;
    auto ending = std::make_unique<RunningCopy>(folder.path());
    REQUIRE(ending->claim() == Claim::FIRST);

    std::atomic<int> outcome{-1};
    std::thread next([&] { outcome = static_cast<int>(RunningCopy(folder.path()).claim(20s)); });
    CHECK(QTest::qWaitFor([&] { return QFile::exists(request_in(folder)); }, 20'000));
    ending.reset();
    next.join();

    CHECK(outcome == static_cast<int>(Claim::FIRST));
    CHECK_FALSE(QFile::exists(request_in(folder)));
}

TEST_CASE("A request made while the first copy was starting is taken when its window is there", "[running-copy]")
{
    const QTemporaryDir folder;
    RunningCopy first(folder.path());
    REQUIRE(first.claim() == Claim::FIRST);
    REQUIRE(QDir(folder.path()).mkpath(QStringLiteral("requests")));
    QFile request(request_in(folder));
    REQUIRE(request.open(QIODevice::WriteOnly));
    request.close();

    QWindow window;
    const QSignalSpy requested(&first, &RunningCopy::requested);
    first.listen(window);
    CHECK(requested.count() == 1);
    CHECK_FALSE(QFile::exists(request_in(folder)));
}

TEST_CASE("A folder that cannot be used does not stop the application, which says why itself", "[running-copy]")
{
    const QTemporaryDir folder;
    QFile in_the_way(folder.filePath(QStringLiteral("file")));
    REQUIRE(in_the_way.open(QIODevice::WriteOnly));
    in_the_way.close();
    CHECK(RunningCopy(folder.filePath(QStringLiteral("file/store"))).claim() == Claim::FIRST);
}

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

QStringList requests_in(const QTemporaryDir& folder)
{
    // Not the temporary file that a request is before it is complete.
    return QDir(folder.filePath(QStringLiteral("requests"))).entryList({QStringLiteral("*.json")}, QDir::Files);
}

/// What a copy started with `file` does, on a thread of its own as if it were another process.
std::thread later_copy(const QTemporaryDir& folder, const QString& file, std::atomic<int>& outcome)
{
    return std::thread(
        [path = folder.path(), file, &outcome]
        {
            RunningCopy copy(path);
            copy.set_file(file);
            outcome = static_cast<int>(copy.claim(20s));
        });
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

    std::atomic<int> outcome{-1};
    std::thread second = later_copy(folder, QString(), outcome);
    CHECK(QTest::qWaitFor([&] { return outcome != -1; }, 20'000));
    second.join();

    CHECK(outcome == static_cast<int>(Claim::HANDED_OVER));
    REQUIRE(requested.count() == 1);
    CHECK(requested.at(0).at(0).toString().isEmpty());
    CHECK_FALSE(window.windowStates().testFlag(Qt::WindowMinimized));
    CHECK(requests_in(folder).isEmpty());
}

TEST_CASE("Two setup files opened at once both reach the running copy", "[running-copy]")
{
    const QTemporaryDir folder;
    RunningCopy first(folder.path());
    REQUIRE(first.claim() == Claim::FIRST);

    const QString one = folder.filePath(QStringLiteral("one.ejconfig"));
    const QString two = folder.filePath(QStringLiteral("caf\u00e9 two.ejconfig"));
    std::atomic<int> outcome_one{-1};
    std::atomic<int> outcome_two{-1};
    std::thread second = later_copy(folder, one, outcome_one);
    std::thread third = later_copy(folder, two, outcome_two);
    // Both are waiting before the first has a window.
    CHECK(QTest::qWaitFor([&] { return requests_in(folder).size() == 2; }, 20'000));

    const QSignalSpy requested(&first, &RunningCopy::requested);
    QWindow window;
    first.listen(window);
    CHECK(QTest::qWaitFor([&] { return outcome_one != -1 && outcome_two != -1; }, 20'000));
    second.join();
    third.join();

    CHECK(outcome_one == static_cast<int>(Claim::HANDED_OVER));
    CHECK(outcome_two == static_cast<int>(Claim::HANDED_OVER));
    REQUIRE(requested.count() == 2);
    const QStringList files{requested.at(0).at(0).toString(), requested.at(1).at(0).toString()};
    CHECK(files.contains(one));
    CHECK(files.contains(two));
}

TEST_CASE("A request that another program has open is taken when that program closes it", "[running-copy]")
{
    const QTemporaryDir folder;
    RunningCopy first(folder.path());
    REQUIRE(first.claim() == Claim::FIRST);
    REQUIRE(QDir(folder.path()).mkpath(QStringLiteral("requests")));
    const QString path = folder.filePath(QStringLiteral("requests/one.json"));
    QFile request(path);
    REQUIRE(request.open(QIODevice::WriteOnly));
    REQUIRE(request.write("{}") == 2);
    request.close();
    QFile scanner(path);
    REQUIRE(scanner.open(QIODevice::ReadOnly));

    const QSignalSpy requested(&first, &RunningCopy::requested);
    QWindow window;
    // On Windows, a file that is open cannot be removed.
    first.listen(window);
    scanner.close();
    CHECK(QTest::qWaitFor([&] { return requested.count() == 1; }, 5'000));
    CHECK(requests_in(folder).isEmpty());
}

TEST_CASE("The running copy is given the full path, because it has a folder of its own", "[running-copy]")
{
    const QTemporaryDir folder;
    RunningCopy first(folder.path());
    REQUIRE(first.claim() == Claim::FIRST);
    QWindow window;
    first.listen(window);
    const QSignalSpy requested(&first, &RunningCopy::requested);

    std::atomic<int> outcome{-1};
    std::thread second = later_copy(folder, QStringLiteral("here.ejconfig"), outcome);
    CHECK(QTest::qWaitFor([&] { return outcome != -1; }, 20'000));
    second.join();
    REQUIRE(requested.count() == 1);
    CHECK(requested.at(0).at(0).toString() == QDir::current().absoluteFilePath(QStringLiteral("here.ejconfig")));
}

TEST_CASE("A second copy gives up when the first does not answer, and leaves no request behind", "[running-copy]")
{
    const QTemporaryDir folder;
    RunningCopy first(folder.path());
    REQUIRE(first.claim() == Claim::FIRST);

    CHECK(RunningCopy(folder.path()).claim(200ms) == Claim::NO_ANSWER);
    CHECK(requests_in(folder).isEmpty());
}

TEST_CASE("A copy started while the last one is ending takes its place", "[running-copy]")
{
    const QTemporaryDir folder;
    auto ending = std::make_unique<RunningCopy>(folder.path());
    REQUIRE(ending->claim() == Claim::FIRST);

    std::atomic<int> outcome{-1};
    std::thread next = later_copy(folder, QString(), outcome);
    CHECK(QTest::qWaitFor([&] { return !requests_in(folder).isEmpty(); }, 20'000));
    ending.reset();
    next.join();

    CHECK(outcome == static_cast<int>(Claim::FIRST));
    CHECK(requests_in(folder).isEmpty());
}

TEST_CASE("A request made while the first copy was starting is taken when its window is there", "[running-copy]")
{
    const QTemporaryDir folder;
    RunningCopy first(folder.path());
    REQUIRE(first.claim() == Claim::FIRST);
    REQUIRE(QDir(folder.path()).mkpath(QStringLiteral("requests")));
    QFile request(folder.filePath(QStringLiteral("requests/one.json")));
    REQUIRE(request.open(QIODevice::WriteOnly));
    request.close();

    QWindow window;
    const QSignalSpy requested(&first, &RunningCopy::requested);
    first.listen(window);
    CHECK(requested.count() == 1);
    CHECK(requests_in(folder).isEmpty());
}

TEST_CASE("A folder that cannot be used does not stop the application, which says why itself", "[running-copy]")
{
    const QTemporaryDir folder;
    QFile in_the_way(folder.filePath(QStringLiteral("file")));
    REQUIRE(in_the_way.open(QIODevice::WriteOnly));
    in_the_way.close();
    CHECK(RunningCopy(folder.filePath(QStringLiteral("file/store"))).claim() == Claim::FIRST);
}

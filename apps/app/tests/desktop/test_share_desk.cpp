// SPDX-License-Identifier: GPL-3.0-or-later
#include "desktop/share_desk.hpp"

#include <catch2/catch_test_macros.hpp>

#include <QClipboard>
#include <QFile>
#include <QGuiApplication>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <vector>

using namespace ej::desktop;
using ej::bridge::ShareOutcome;
using ej::bridge::ShareRequest;
using ej::bridge::ShareResult;

namespace
{

/// A desk, and how each share ended.
struct Rig
{
    void share(ShareRequest request)
    {
        desk.present(std::move(request), [this](const ShareResult& result) { ends.push_back(result.m_Outcome); });
    }
    void share_text()
    {
        ShareRequest request;
        request.m_Text = "Tester: Sam Ex\u00E1mple\n09:42 Wrong Response";
        request.m_FileName = "field-test-2026-11-07.txt";
        share(std::move(request));
    }

    ShareDesk desk;
    std::vector<ShareOutcome> ends;
    QTemporaryDir folder;
};

QByteArray content_of(const QString& path)
{
    QFile file(path);
    REQUIRE(file.open(QIODevice::ReadOnly));
    return file.readAll();
}

} // namespace

TEST_CASE("A text to share asks once, and nothing has ended yet", "[share-desk]")
{
    Rig rig;
    const QSignalSpy asked(&rig.desk, &ShareDesk::asked);
    rig.share_text();
    REQUIRE(asked.count() == 1);
    CHECK(asked.at(0).at(0).toBool());
    CHECK(asked.at(0).at(1).toString() == QStringLiteral("field-test-2026-11-07.txt"));
    CHECK(rig.ends.empty());
}

TEST_CASE("Copy puts the text on the clipboard and counts as shared, once", "[share-desk]")
{
    Rig rig;
    rig.share_text();
    rig.desk.copy();
    rig.desk.copy();
    rig.desk.cancel();
    CHECK(QGuiApplication::clipboard()->text() == QStringLiteral("Tester: Sam Ex\u00E1mple\n09:42 Wrong Response"));
    CHECK(rig.ends == std::vector{ShareOutcome::SHARED});
}

TEST_CASE("A saved text is the file, byte for byte, and counts as shared", "[share-desk]")
{
    Rig rig;
    const QString path = rig.folder.filePath(QStringLiteral("my log.txt"));
    rig.share_text();
    rig.desk.saveTo(QUrl::fromLocalFile(path));
    CHECK(rig.ends == std::vector{ShareOutcome::SHARED});
    CHECK(content_of(path) == QByteArray("Tester: Sam Ex\u00E1mple\n09:42 Wrong Response"));
}

// The sandbox of the Mac App Store gives the application the chosen file and nothing else in its folder. A folder that
// takes no new file is the same to it on the Mac and Linux (not for an administrator, who may write everywhere).
TEST_CASE("A text is saved where no other file can be made", "[share-desk]")
{
    Rig rig;
    const QString path = rig.folder.filePath(QStringLiteral("log.txt"));
    QFile before(path);
    REQUIRE(before.open(QIODevice::WriteOnly));
    before.close();
    REQUIRE(QFile::setPermissions(rig.folder.path(), QFile::ReadOwner | QFile::ExeOwner));
    rig.share_text();
    rig.desk.saveTo(QUrl::fromLocalFile(path));
    REQUIRE(QFile::setPermissions(rig.folder.path(), QFile::ReadOwner | QFile::WriteOwner | QFile::ExeOwner));
    CHECK(rig.ends == std::vector{ShareOutcome::SHARED});
    CHECK(content_of(path) == QByteArray("Tester: Sam Ex\u00E1mple\n09:42 Wrong Response"));
}

TEST_CASE("A place that cannot be written is a failure and not a share", "[share-desk]")
{
    Rig rig;
    rig.share_text();
    rig.desk.saveTo(QUrl::fromLocalFile(rig.folder.filePath(QStringLiteral("missing/log.txt"))));
    CHECK(rig.ends == std::vector{ShareOutcome::FAILED});
}

TEST_CASE("Cancel, and a second share, end the first as cancelled", "[share-desk]")
{
    Rig rig;
    rig.share_text();
    rig.desk.cancel();
    CHECK(rig.ends == std::vector{ShareOutcome::CANCELLED});
    rig.share_text();
    rig.share_text();
    CHECK(rig.ends == std::vector{ShareOutcome::CANCELLED, ShareOutcome::CANCELLED});
}

TEST_CASE("A file is offered under its own name, and a copy of it is saved", "[share-desk]")
{
    Rig rig;
    const QString source = rig.folder.filePath(QStringLiteral("field-test-2026-11-07.csv"));
    QFile file(source);
    REQUIRE(file.open(QIODevice::WriteOnly));
    REQUIRE(file.write("Date\r\n") == 6);
    file.close();
    const QSignalSpy asked(&rig.desk, &ShareDesk::asked);

    ShareRequest request;
    request.m_File = source.toStdU16String();
    rig.share(request);
    REQUIRE(asked.count() == 1);
    CHECK_FALSE(asked.at(0).at(0).toBool());
    CHECK(asked.at(0).at(1).toString() == QStringLiteral("field-test-2026-11-07.csv"));

    const QString copy = rig.folder.filePath(QStringLiteral("copy.csv"));
    rig.desk.saveTo(QUrl::fromLocalFile(copy));
    CHECK(content_of(copy) == QByteArray("Date\r\n"));
    CHECK(QFile::exists(source));

    // The temporary file can be gone, and a file has no text to copy.
    REQUIRE(QFile::remove(source));
    rig.share(request);
    rig.desk.saveTo(QUrl::fromLocalFile(copy));
    rig.share(request);
    rig.desk.copy();
    CHECK(rig.ends == std::vector{ShareOutcome::SHARED, ShareOutcome::FAILED, ShareOutcome::FAILED});
}

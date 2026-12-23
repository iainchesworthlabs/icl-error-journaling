// SPDX-License-Identifier: GPL-3.0-or-later
// WhatsNewNotes: the shape of the notes, that this version has some, and that the App Store text says the same.
#include "error_journaling/version.hpp"
#include "input_components_support.hpp"
#include "rig/ui_rig.hpp"

#include <catch2/catch_test_macros.hpp>

#include <QFile>
#include <QQuickItem>
#include <QString>
#include <QStringList>
#include <QVariantList>
#include <QVariantMap>
#include <QVersionNumber>

using namespace ej::ui;
using namespace ej::ui::input;

namespace
{

constexpr auto PROBE = R"(
    Item {
        objectName: "probe"
        property var releases: WhatsNewNotes.releases
    })";

QVariantList load_releases(UiRig& rig)
{
    REQUIRE(load_host(rig, QString::fromLatin1(PROBE)) != nullptr);
    INFO(rig.errors().toStdString());
    QVariantList releases = require_item(rig, QStringLiteral("probe"))->property("releases").toList();
    REQUIRE_FALSE(releases.isEmpty());
    return releases;
}

QVersionNumber version_of(const QVariant& release)
{
    return QVersionNumber::fromString(release.toMap().value(QStringLiteral("version")).toString());
}

} // namespace

TEST_CASE("whats_new.notes: the newest version is first, and each has changes in plain text", "[ui][whats_new]")
{
    UiRig rig;
    const QVariantList releases = load_releases(rig);
    QVersionNumber previous;
    for (const QVariant& release : releases)
    {
        const QVersionNumber version = version_of(release);
        INFO(version.toString().toStdString());
        CHECK(version.segmentCount() == 3);
        CHECK((previous.isNull() || version < previous));
        previous = version;

        const QStringList changes = release.toMap().value(QStringLiteral("changes")).toStringList();
        CHECK_FALSE(changes.isEmpty());
        for (const QString& change : changes)
        {
            INFO(change.toStdString());
            CHECK_FALSE(change.trimmed().isEmpty());
            CHECK_FALSE(change.contains(QLatin1Char('<')));
            CHECK_FALSE(change.contains(QLatin1Char('\n')));
            CHECK_FALSE(change.contains(QStringLiteral("http")));
        }
    }
}

TEST_CASE("whats_new.notes: this minor version has notes", "[ui][whats_new]")
{
    UiRig rig;
    const QVersionNumber newest = version_of(load_releases(rig).constFirst());
    CHECK(newest >= QVersionNumber(error_journaling::VERSION_MAJOR, error_journaling::VERSION_MINOR));
}

TEST_CASE("whats_new.notes: the App Store text of this version has the same lines", "[ui][whats_new]")
{
    UiRig rig;
    const QVariantMap newest = load_releases(rig).constFirst().toMap();
    if (newest.value(QStringLiteral("version")).toString() != error_journaling::version_text())
    {
        SKIP("the newest notes are not of this version");
    }
    QStringList expected;
    for (const QString& change : newest.value(QStringLiteral("changes")).toStringList())
    {
        expected.append(QStringLiteral("- ") + change);
    }
    QFile store(QStringLiteral(EJ_STORE_RELEASE_NOTES));
    REQUIRE(store.open(QIODevice::ReadOnly | QIODevice::Text));
    CHECK(QString::fromUtf8(store.readAll()).trimmed().toStdString() == expected.join(QLatin1Char('\n')).toStdString());
}

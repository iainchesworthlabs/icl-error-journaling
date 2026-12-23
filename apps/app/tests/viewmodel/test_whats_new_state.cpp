// SPDX-License-Identifier: GPL-3.0-or-later
// WhatsNewState: which version's What's New was seen. An update from a version that kept no such file has the notes
// after 1.0.1 new, a version is new once, and a damaged file counts as none.
#include "viewmodel/whats_new_state.hpp"

#include <catch2/catch_test_macros.hpp>

#include <QFile>
#include <QString>
#include <QTemporaryDir>

using namespace ej;
using viewmodel::WhatsNewState;

namespace
{

struct Fixture
{
    QTemporaryDir m_Dir;

    QString file() const
    {
        return m_Dir.filePath(QStringLiteral("whats-new.ini"));
    }

    WhatsNewState open(const char* version) const
    {
        return WhatsNewState(file(), QString::fromLatin1(version));
    }

    void write(const QByteArray& text) const
    {
        QFile out(file());
        REQUIRE(out.open(QIODevice::WriteOnly));
        out.write(text);
    }
};

const QString V1_0 = QStringLiteral("1.0.0");
const QString V1_1 = QStringLiteral("1.1.0");
const QString V1_2 = QStringLiteral("1.2.0");
const QString V1_10 = QStringLiteral("1.10.0");

} // namespace

TEST_CASE("whats_new.state: an update from a version that kept no file has the notes after 1.0.1 new",
          "[unit][whats_new]")
{
    const Fixture fixture;
    REQUIRE(fixture.m_Dir.isValid());
    const WhatsNewState state = fixture.open("1.1.0");
    CHECK_FALSE(state.isNew(V1_0));
    CHECK(state.includes(V1_0));
    CHECK(state.isNew(V1_1));
    // The notes of a version that is not out yet are neither new nor included.
    CHECK_FALSE(state.isNew(V1_2));
    CHECK_FALSE(state.includes(V1_2));
    CHECK(state.includes(V1_1));
    CHECK_FALSE(state.includes(QStringLiteral("not a version")));
}

TEST_CASE("whats_new.state: a version that was seen is not new after a restart, and the next one is",
          "[unit][whats_new]")
{
    const Fixture fixture;
    REQUIRE(fixture.m_Dir.isValid());
    {
        WhatsNewState state = fixture.open("1.1.0");
        state.markSeen();
        CHECK_FALSE(state.isNew(V1_1));
        // It is still there to read again.
        CHECK(state.includes(V1_1));
    }
    CHECK_FALSE(fixture.open("1.1.0").isNew(V1_1));

    // Versions compare as numbers, not as text: 1.10 is after 1.2.
    const WhatsNewState later = fixture.open("1.10.0");
    CHECK_FALSE(later.isNew(V1_1));
    CHECK(later.isNew(V1_2));
    CHECK(later.isNew(V1_10));
}

TEST_CASE("whats_new.state: an older app does not lower the version seen", "[unit][whats_new]")
{
    const Fixture fixture;
    REQUIRE(fixture.m_Dir.isValid());
    fixture.open("1.2.0").markSeen();
    fixture.open("1.1.0").markSeen();
    CHECK_FALSE(fixture.open("1.2.0").isNew(V1_2));
}

TEST_CASE("whats_new.state: a damaged file counts as none, and an empty path keeps nothing", "[unit][whats_new]")
{
    const Fixture fixture;
    REQUIRE(fixture.m_Dir.isValid());
    fixture.write("[whatsNew]\nseenVersion=nonsense\n");
    CHECK(fixture.open("1.1.0").isNew(V1_1));

    WhatsNewState nowhere(QString(), V1_1);
    nowhere.markSeen();
    CHECK_FALSE(nowhere.isNew(V1_1));
    CHECK(WhatsNewState(QString(), V1_1).isNew(V1_1));
}

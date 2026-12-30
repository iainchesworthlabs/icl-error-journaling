// SPDX-License-Identifier: GPL-3.0-or-later
// BoardState (Stage 14, I-5): the second board is off until it is turned on, a new install turns it on, an upgrade
// keeps what the person had, the last board is remembered, and turning the board off while on it goes back to Errors.
#include "viewmodel/board_state.hpp"

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>

#include <QFile>
#include <QSignalSpy>
#include <QString>
#include <QTemporaryDir>
#include <memory>

using namespace ej;
using viewmodel::BoardState;

namespace
{

struct Fixture
{
    QTemporaryDir m_Dir;

    QString file() const
    {
        return m_Dir.filePath(QStringLiteral("board-state.ini"));
    }

    std::unique_ptr<BoardState> open() const
    {
        return std::make_unique<BoardState>(file());
    }
};

} // namespace

TEST_CASE("shell.default_off: without a file, as after an upgrade, the second board is off and the app opens on Errors",
          "[unit][shell]")
{
    const Fixture fixture;
    REQUIRE(fixture.m_Dir.isValid());
    const auto state = fixture.open();
    CHECK_FALSE(state->interactions_enabled());
    CHECK(state->last_board() == QStringLiteral("errors"));
    // An empty path keeps nothing.
    CHECK_FALSE(BoardState(QString()).interactions_enabled());
}

TEST_CASE("shell.new_install: a new install turns the second board on and keeps it", "[unit][shell]")
{
    const Fixture fixture;
    REQUIRE(fixture.m_Dir.isValid());
    {
        const auto state = fixture.open();
        QSignalSpy enabled(state.get(), &BoardState::interactionsEnabledChanged);
        state->turnOnForNewInstall();
        state->turnOnForNewInstall();
        CHECK(state->interactions_enabled());
        CHECK(state->last_board() == QStringLiteral("errors"));
        CHECK(enabled.count() == 1);
    }
    // The next launch, with the setup done, does not say again that the install is new.
    CHECK(fixture.open()->interactions_enabled());
}

TEST_CASE("shell.new_install: a choice that is stored already is kept", "[unit][shell]")
{
    const Fixture fixture;
    REQUIRE(fixture.m_Dir.isValid());
    const char* const contents = GENERATE("[boards]\nobservationsEnabled=false\nlast=errors\n",
                                          "[boards]\ninteractionsEnabled=false\nlast=errors\n");
    QFile file(fixture.file());
    REQUIRE(file.open(QIODevice::WriteOnly));
    file.write(contents);
    file.close();
    const auto state = fixture.open();
    state->turnOnForNewInstall();
    CHECK_FALSE(state->interactions_enabled());

    // So is one made in this run: the person turned the board off before the setup was done.
    BoardState unsaved{QString()};
    unsaved.turnOnForNewInstall();
    unsaved.set_interactions_enabled(false);
    unsaved.turnOnForNewInstall();
    CHECK_FALSE(unsaved.interactions_enabled());
}

TEST_CASE("shell.last_board: the board last used is what the app reopens on", "[unit][shell]")
{
    const Fixture fixture;
    REQUIRE(fixture.m_Dir.isValid());
    {
        const auto state = fixture.open();
        state->set_interactions_enabled(true);
        QSignalSpy changed(state.get(), &BoardState::lastBoardChanged);
        state->set_last_board(QStringLiteral("interactions"));
        CHECK(state->last_board() == QStringLiteral("interactions"));
        CHECK(changed.count() == 1);
        // The same board again says nothing more.
        state->set_last_board(QStringLiteral("interactions"));
        CHECK(changed.count() == 1);
    }
    const auto reopened = fixture.open();
    CHECK(reopened->interactions_enabled());
    CHECK(reopened->last_board() == QStringLiteral("interactions"));
}

TEST_CASE("shell.toggle: off while on the Interactions board goes to Errors, and the board is never last while off",
          "[unit][shell]")
{
    const Fixture fixture;
    REQUIRE(fixture.m_Dir.isValid());
    const auto state = fixture.open();
    // The second board cannot be the last board while it is off.
    state->set_last_board(QStringLiteral("interactions"));
    CHECK(state->last_board() == QStringLiteral("errors"));

    state->set_interactions_enabled(true);
    state->set_last_board(QStringLiteral("interactions"));
    QSignalSpy board(state.get(), &BoardState::lastBoardChanged);
    QSignalSpy enabled(state.get(), &BoardState::interactionsEnabledChanged);
    state->set_interactions_enabled(false);
    CHECK(state->last_board() == QStringLiteral("errors"));
    CHECK(board.count() == 1);
    CHECK(enabled.count() == 1);

    // What was saved says the same after a restart.
    const auto reopened = fixture.open();
    CHECK_FALSE(reopened->interactions_enabled());
    CHECK(reopened->last_board() == QStringLiteral("errors"));
}

TEST_CASE("shell.default_off: a damaged file is a v1 install", "[unit][shell]")
{
    const Fixture fixture;
    REQUIRE(fixture.m_Dir.isValid());
    QFile file(fixture.file());
    REQUIRE(file.open(QIODevice::WriteOnly));
    file.write("[boards]\ninteractionsEnabled=yes please\nlast=interactions\n");
    file.close();
    const auto state = fixture.open();
    CHECK_FALSE(state->interactions_enabled());
    CHECK(state->last_board() == QStringLiteral("errors"));
}

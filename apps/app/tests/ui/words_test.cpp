// SPDX-License-Identifier: GPL-3.0-or-later
// Words: the texts of the app say what a mouse does on a computer, and are left alone on a phone.
#include "input_components_support.hpp"
#include "rig/ui_rig.hpp"

#include <catch2/catch_test_macros.hpp>

#include <QMetaObject>
#include <QQuickItem>
#include <QRegularExpression>
#include <QString>

using namespace ej::ui;
using namespace ej::ui::input;

namespace
{

QQuickItem* load_words(UiRig& rig)
{
    QQuickItem* host = load_host(rig, QStringLiteral(R"(
        property alias computer: words.computer
        QtObject { id: words; property bool computer: false; onComputerChanged: Words.computer = computer }
        function say(text: string): string { return Words.forInput(text); }
        function help(): string {
            return HelpTopics.topics.map(topic => topic.paragraphs.map(text => Words.forInput(text)).join("\n")).join("\n");
        })"));
    INFO(rig.errors().toStdString());
    REQUIRE(host != nullptr);
    return host;
}

QString say(QQuickItem* host, const char* text)
{
    QString said;
    REQUIRE(QMetaObject::invokeMethod(host, "say", qReturnArg(said), QString::fromUtf8(text)));
    return said;
}

} // namespace

TEST_CASE("words.phone: a phone has the texts as they are written", "[ui][words]")
{
    UiRig rig;
    QQuickItem* host = load_words(rig);
    CHECK(say(host, "Double-tap a tile to log it.") == QStringLiteral("Double-tap a tile to log it."));
}

TEST_CASE("words.computer: a computer has the same texts for a mouse", "[ui][words]")
{
    UiRig rig;
    QQuickItem* host = load_words(rig);
    host->setProperty("computer", true);
    CHECK(say(host, "Double-tap a tile to log it.") == QStringLiteral("Double-click a tile to log it."));
    CHECK(say(host, "Tap a line to edit it. Swipe left to show Copy and Delete.") ==
          QStringLiteral("Click a line to edit it. Right-click it to show Copy and Delete."));
    CHECK(say(host, "The app removes it from this phone.") == QStringLiteral("The app removes it from this computer."));
    // Only whole words: a tapestry is not a clickestry.
    CHECK(say(host, "tapestry") == QStringLiteral("tapestry"));

    // The in-app help has no word left that belongs to a finger.
    QString help;
    REQUIRE(QMetaObject::invokeMethod(host, "help", qReturnArg(help)));
    REQUIRE_FALSE(help.isEmpty());
    static const QRegularExpression finger(QStringLiteral("\\b(tap|taps|swipe|phone|touch)\\b"),
                                           QRegularExpression::CaseInsensitiveOption);
    CHECK(finger.match(help).captured().toStdString().empty());
}

// SPDX-License-Identifier: GPL-3.0-or-later
// WhatsNewSheet on its own, over the real WhatsNewState and made-up notes; app_flow_test.cpp (`whats_new.shell*`) opens
// it as the app does.
#include "container_support.hpp"
#include "rig/ui_checks.hpp"
#include "rig/ui_rig.hpp"
#include "viewmodel/whats_new_state.hpp"

#include <catch2/catch_test_macros.hpp>

#include <QMetaObject>
#include <QQuickItem>
#include <QString>
#include <QStringList>
#include <QVariantList>
#include <QVariantMap>

using namespace ej::ui;
using namespace ej::ui::containers;
using namespace std::chrono_literals;
using ej::viewmodel::WhatsNewState;

namespace
{

QVariantMap release(const char* version, int changes)
{
    QStringList lines;
    for (int i = 1; i <= changes; ++i)
    {
        lines.append(QStringLiteral("Change %1 of version %2.").arg(i).arg(QString::fromLatin1(version)));
    }
    return {{QStringLiteral("version"), QString::fromLatin1(version)}, {QStringLiteral("changes"), lines}};
}

QQuickItem* load_sheet(UiRig& rig, WhatsNewState& state, int changes = 2)
{
    const QVariantList releases{release("1.3.0", changes), release("1.2.0", changes), release("1.1.0", changes)};
    QQuickItem* sheet =
        rig.load(QStringLiteral("WhatsNewSheet"), {{QStringLiteral("overrideInsets"), true},
                                                   {QStringLiteral("overrideTop"), 59},
                                                   {QStringLiteral("overrideBottom"), 34},
                                                   {QStringLiteral("seen"), QVariant::fromValue(&state)},
                                                   {QStringLiteral("releases"), releases}});
    INFO(rig.errors().toStdString());
    REQUIRE(sheet != nullptr);
    return sheet;
}

void call(UiRig& rig, QQuickItem* sheet, const char* function)
{
    REQUIRE(QMetaObject::invokeMethod(sheet, function));
    rig.advance(500ms);
}

QStringList texts_of(UiRig& rig, const char* name)
{
    QStringList texts;
    for (QQuickItem* item : rig.find_items(QString::fromLatin1(name)))
    {
        texts.append(item->property("text").toString());
    }
    return texts;
}

} // namespace

TEST_CASE("whats_new.sheet: an update shows the versions since the last one seen, newest first, and only once",
          "[ui][whats_new]")
{
    UiRig rig;
    // The app is 1.2.0: the notes of 1.3.0 are not out yet.
    WhatsNewState state(QString(), QStringLiteral("1.2.0"));
    QQuickItem* sheet = load_sheet(rig, state);
    CHECK_FALSE(sheet->property("isOpen").toBool());
    CHECK(sheet->property("hasNotes").toBool());

    call(rig, sheet, "showNew");
    CHECK(sheet->property("isOpen").toBool());
    CHECK(texts_of(rig, "whatsNewVersion") ==
          QStringList{QStringLiteral("Version 1.2.0"), QStringLiteral("Version 1.1.0")});
    const QStringList changes = texts_of(rig, "whatsNewChange");
    REQUIRE(changes.size() == 4);
    CHECK(changes.constFirst() == QStringLiteral("Change 1 of version 1.2.0."));

    rig.tap(rig.find(QStringLiteral("navTrailing"), rig.find(QStringLiteral("whatsNewBar"))));
    rig.advance(500ms);
    CHECK_FALSE(sheet->property("isOpen").toBool());

    // Seen: it does not open by itself again, and it can still be asked for.
    call(rig, sheet, "showNew");
    CHECK_FALSE(sheet->property("isOpen").toBool());
    call(rig, sheet, "showAll");
    CHECK(sheet->property("isOpen").toBool());
    CHECK(texts_of(rig, "whatsNewVersion").size() == 2);
}

TEST_CASE("whats_new.sheet: an app older than every note has nothing to show", "[ui][whats_new]")
{
    UiRig rig;
    WhatsNewState state(QString(), QStringLiteral("1.0.1"));
    QQuickItem* sheet = load_sheet(rig, state);
    CHECK_FALSE(sheet->property("hasNotes").toBool());
    call(rig, sheet, "showNew");
    call(rig, sheet, "showAll");
    CHECK_FALSE(sheet->property("isOpen").toBool());
}

TEST_CASE("whats_new.sheet: the sheet is as tall as its text, stays in the window and scrolls when the text is long",
          "[ui][whats_new]")
{
    UiRig rig;
    WhatsNewState state(QString(), QStringLiteral("1.1.0"));

    SECTION("a short list does not scroll")
    {
        QQuickItem* sheet = load_sheet(rig, state);
        call(rig, sheet, "showNew");
        CHECK(rig.geometry(rig.find(QStringLiteral("sheetPanel"))).height() < rig.geometry(sheet).height() / 2);
        QQuickItem* flick = rig.find(QStringLiteral("whatsNewFlickable"));
        CHECK(flick->property("contentHeight").toDouble() <= flick->height() + 1.0);
    }

    SECTION("a long list at the largest text size scrolls inside the window")
    {
        QQuickItem* sheet = load_sheet(rig, state, 12);
        rig.set_text_scale(3.0);
        call(rig, sheet, "showNew");
        rig.layout();
        CHECK(rig.geometry(rig.find(QStringLiteral("sheetPanel"))).top() >= 0);
        QQuickItem* flick = rig.find(QStringLiteral("whatsNewFlickable"));
        CHECK(flick->property("contentHeight").toDouble() > flick->height());
        CHECK(rig.geometry(flick).bottom() <= rig.geometry(sheet).bottom() + 1.0);
    }
}

TEST_CASE("whats_new.sheet: a screen reader reads each version as a heading and each change, and not the bullets",
          "[ui][whats_new][a11y]")
{
    UiRig rig;
    WhatsNewState state(QString(), QStringLiteral("1.1.0"));
    QQuickItem* sheet = load_sheet(rig, state);
    call(rig, sheet, "showNew");
    CHECK(sheet->property("accessibleName").toString() == QStringLiteral("What’s new"));
    for (const bool dark : {false, true})
    {
        CAPTURE(dark);
        rig.set_dark(dark);
        rig.layout();
        expect_clean(check_names(rig));
        expect_clean(check_targets(rig));
        const std::vector<Node> reached = rig.accessible_tree();
        const Node* version = find_node(reached, QStringLiteral("whatsNewVersion"));
        REQUIRE(version != nullptr);
        CHECK(version->m_Role == QAccessible::Heading);
        CHECK(find_node(reached, QStringLiteral("whatsNewChange")) != nullptr);
        for (const Node& node : reached)
        {
            CHECK(node.m_Name != QStringLiteral("•"));
        }
    }
}

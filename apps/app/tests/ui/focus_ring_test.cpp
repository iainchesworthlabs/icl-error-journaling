// SPDX-License-Identifier: GPL-3.0-or-later
// FocusRing, and the controls that show it: each can be reached with the Tab key and used with Return and Space.
#include "input_components_support.hpp"
#include "rig/ui_rig.hpp"

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>

#include <QQuickItem>
#include <QQuickWindow>
#include <QSignalSpy>

using namespace ej::ui;
using namespace ej::ui::input;

TEST_CASE("focus_ring.look: it is there only while it is shown, outside its control by its reach", "[ui][focus_ring]")
{
    UiRig rig;
    REQUIRE(load_host(rig, QStringLiteral(R"(
        Item {
            id: control
            objectName: "control"
            x: 50; y: 50; width: 100; height: 44
            FocusRing { target: control; reach: 3; shown: control.activeFocus }
        })")) != nullptr);
    QQuickItem* control = require_item(rig, QStringLiteral("control"));
    CHECK(rig.find_item(QStringLiteral("focusRing")) == nullptr);
    control->forceActiveFocus(Qt::TabFocusReason);
    QQuickItem* ring = require_item(rig, QStringLiteral("focusRing"));
    CHECK(ring->isVisible());
    CHECK(rig.geometry(ring) == QRectF(47, 47, 106, 50));
    CHECK(require_object(ring, "border")->property("color").value<QColor>() == theme_colour(rig, "primaryText"));

    control->setFocus(false);
    rig.settle();
    CHECK(rig.find_item(QStringLiteral("focusRing")) == nullptr);
}

TEST_CASE("focus_ring.controls: each button of the bars and cards is reached with Tab and used with Return and Space",
          "[ui][focus_ring][keys]")
{
    struct Control
    {
        const char* m_Source;
        const char* m_Button;
        const char* m_Signal;
    };
    const Control control = GENERATE(
        Control{R"(NavBar { objectName: "subject"; width: 400; title: "Edit"; leadingText: "Cancel" })", "navLeading",
                SIGNAL(leadingTriggered())},
        Control{R"(NavBar { objectName: "subject"; width: 400; title: "Edit"; trailingText: "Save" })", "navTrailing",
                SIGNAL(trailingTriggered())},
        Control{R"(NavBar { objectName: "subject"; width: 400; title: "Edit"; helpName: "Help with editing" })",
                "navHelp", SIGNAL(helpTriggered())},
        Control{R"(LastEntryBar { objectName: "subject"; width: 370; lastLine: "10:20 Timed Out"; entryCount: 1 })",
                "subject", SIGNAL(tapped())},
        Control{R"(FirstRunTip { objectName: "subject"; width: 370; title: "Tip"; message: "Double-tap a tile." })",
                "tipClose", SIGNAL(closeRequested())},
        Control{R"(Banner { objectName: "subject"; width: 370; title: "Not saved"; message: "Try again." })",
                "bannerClose", SIGNAL(closeRequested())},
        Control{R"(UndoToast { objectName: "subject"; width: 370; active: true; text: "Timed Out logged at 10:20"
                    undoing: false; generation: 1; windowMs: 5000 })",
                "toastUndo", SIGNAL(undoRequested())});
    UiRig rig;
    REQUIRE(load_host(rig, QString::fromUtf8(control.m_Source)) != nullptr);
    INFO(control.m_Source);
    QSignalSpy used(require_item(rig, QStringLiteral("subject")), control.m_Signal);

    // A window that has just become active has the focus on nothing in it.
    rig.window().contentItem()->forceActiveFocus();
    rig.key(Qt::Key_Tab);
    CHECK(require_item(rig, QString::fromUtf8(control.m_Button))->hasActiveFocus());
    rig.key(Qt::Key_Return);
    CHECK(used.count() == 1);
    rig.key(Qt::Key_Space);
    CHECK(used.count() == 2);
}

TEST_CASE("focus_ring.reveal: a control that the focus reaches is scrolled into view", "[ui][focus_ring][keys]")
{
    UiRig rig;
    REQUIRE(load_host(rig, QStringLiteral(R"(
        Flickable {
            id: flick
            objectName: "flick"
            width: 300; height: 200; contentWidth: 300; contentHeight: 1000
            Item { objectName: "low"; y: 800; width: 100; height: 44
                onActiveFocusChanged: Keyboard.revealControl(this) }
        })")) != nullptr);
    require_item(rig, QStringLiteral("low"))->forceActiveFocus(Qt::TabFocusReason);
    const double top = require_item(rig, QStringLiteral("flick"))->property("contentY").toDouble();
    CHECK(top <= 800);
    CHECK(top + 200 >= 844);
}

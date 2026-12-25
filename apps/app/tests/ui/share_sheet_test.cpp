// SPDX-License-Identifier: GPL-3.0-or-later
// ShareSheet on its own: its words and what each row asks for. share_panel_test.cpp has it in the panel that answers.
#include "rig/ui_rig.hpp"

#include <catch2/catch_test_macros.hpp>

#include <QMetaObject>
#include <QQuickItem>
#include <QSignalSpy>
#include <chrono>

using namespace ej::ui;
using namespace std::chrono_literals;

TEST_CASE("share_sheet.rows: each row asks for one thing, and Cancel closes the sheet", "[ui][share]")
{
    UiRig rig;
    QQuickItem* sheet = rig.load(QStringLiteral("ShareSheet"));
    INFO(rig.errors().toStdString());
    REQUIRE(sheet != nullptr);
    QSignalSpy copied(sheet, SIGNAL(copyRequested()));
    QSignalSpy saved(sheet, SIGNAL(saveRequested()));
    REQUIRE(QMetaObject::invokeMethod(sheet, "open"));
    rig.advance(500ms);

    CHECK(sheet->property("accessibleName").toString() == QStringLiteral("Share log"));
    rig.tap(rig.find_item(QStringLiteral("shareSheetCopy")));
    CHECK(copied.count() == 1);
    CHECK(saved.count() == 0);
    rig.tap(rig.find_item(QStringLiteral("shareSheetSave")));
    CHECK(copied.count() == 1);
    CHECK(saved.count() == 1);

    REQUIRE(QMetaObject::invokeMethod(rig.find_item(QStringLiteral("shareSheetBar")), "trailingTriggered"));
    rig.advance(500ms);
    CHECK_FALSE(sheet->property("isOpen").toBool());
}

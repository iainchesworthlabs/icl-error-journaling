// SPDX-License-Identifier: GPL-3.0-or-later
// RowMenu, as SwipeRow opens it: by a right click and by the menu key, with the actions of the row.
#include "input_components_support.hpp"
#include "rig/ui_rig.hpp"

#include <catch2/catch_test_macros.hpp>

#include <QQuickItem>
#include <QQuickWindow>
#include <QSignalSpy>
#include <chrono>

using namespace ej::ui;
using namespace ej::ui::input;
using namespace std::chrono_literals;

namespace
{

QQuickItem* load_row(UiRig& rig, const QString& extra = {})
{
    REQUIRE(load_host(rig, QStringLiteral(R"(
        SwipeRow {
            objectName: "row"
            y: 200
            accessibleName: "10:20 Timed Out"
            %1
        })")
                               .arg(extra)) != nullptr);
    return require_item(rig, QStringLiteral("row"));
}

/// The item in the window's overlay, where a menu is, or null.
QQuickItem* shown(UiRig& rig, const QString& name, QQuickItem* from = nullptr)
{
    QQuickItem* start = from != nullptr ? from : rig.window().contentItem();
    if (start->objectName() == name && start->isVisible())
    {
        return start;
    }
    for (QQuickItem* child : start->childItems())
    {
        if (QQuickItem* found = shown(rig, name, child))
        {
            return found;
        }
    }
    return nullptr;
}

QQuickItem* line_of(UiRig& rig, const char* name)
{
    QQuickItem* line = shown(rig, QString::fromUtf8(name));
    INFO(name);
    REQUIRE(line != nullptr);
    return line;
}

QString text_in(UiRig& rig, QQuickItem* line, const char* name)
{
    const QQuickItem* text = shown(rig, QString::fromUtf8(name), line);
    return text != nullptr ? text->property("text").toString() : QString();
}

} // namespace

TEST_CASE("row_menu.click: a right click opens the menu, and each line does what the row does", "[ui][row_menu]")
{
    UiRig rig;
    QQuickItem* row = load_row(rig);
    QSignalSpy opened(row, SIGNAL(activated()));
    QSignalSpy copied(row, SIGNAL(copyRequested()));
    QSignalSpy deleted(row, SIGNAL(deleteRequested()));

    rig.right_click(row);
    // A right click is not a tap on the row.
    CHECK(opened.count() == 0);
    CHECK(text_in(rig, line_of(rig, "rowMenuOpen"), "rowMenuLabel") == QStringLiteral("Edit"));
    CHECK_FALSE(text_in(rig, line_of(rig, "rowMenuCopy"), "rowMenuKeys").isEmpty());
    rig.tap(line_of(rig, "rowMenuCopy"));
    CHECK(copied.count() == 1);
    rig.advance(300ms);
    CHECK(shown(rig, QStringLiteral("rowMenuCopy")) == nullptr);

    rig.right_click(row);
    rig.tap(line_of(rig, "rowMenuOpen"));
    CHECK(opened.count() == 1);
    rig.advance(300ms);

    rig.right_click(row);
    rig.tap(line_of(rig, "rowMenuDelete"));
    CHECK(deleted.count() == 1);
}

TEST_CASE("row_menu.keys: the menu key opens it, the arrow keys and Return work in it, and Escape closes it",
          "[ui][row_menu][keys]")
{
    UiRig rig;
    QQuickItem* row = load_row(rig);
    QQuickItem* face = require_item(rig, QStringLiteral("face"), row);
    QSignalSpy copied(row, SIGNAL(copyRequested()));
    face->forceActiveFocus(Qt::TabFocusReason);

    rig.key(Qt::Key_F10, Qt::ShiftModifier);
    CHECK(shown(rig, QStringLiteral("rowMenuOpen")) != nullptr);
    rig.key(Qt::Key_Escape);
    rig.advance(300ms);
    CHECK(shown(rig, QStringLiteral("rowMenuOpen")) == nullptr);
    CHECK(face->hasActiveFocus());

    rig.key(Qt::Key_Menu);
    rig.key(Qt::Key_Down);
    rig.key(Qt::Key_Down);
    rig.key(Qt::Key_Return);
    CHECK(copied.count() == 1);
}

TEST_CASE("row_menu.words: a list names its actions, and one without a copy shows no keys for it", "[ui][row_menu]")
{
    UiRig rig;
    QQuickItem* row = load_row(rig, QStringLiteral(R"(openText: "Open"; copyText: "Share"; copyKeys: false)"));
    rig.right_click(row);
    CHECK(text_in(rig, line_of(rig, "rowMenuOpen"), "rowMenuLabel") == QStringLiteral("Open"));
    CHECK(text_in(rig, line_of(rig, "rowMenuCopy"), "rowMenuLabel") == QStringLiteral("Share"));
    CHECK(text_in(rig, line_of(rig, "rowMenuCopy"), "rowMenuKeys").isEmpty());

    row->setProperty("showCopy", false);
    rig.layout();
    CHECK(shown(rig, QStringLiteral("rowMenuCopy")) == nullptr);
}

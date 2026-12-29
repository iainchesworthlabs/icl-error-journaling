// SPDX-License-Identifier: GPL-3.0-or-later
// AppMenuBar: the menus of a Mac and the commands in them. The bar is the system's own on a Mac; here Qt draws it.
#include "input_components_support.hpp"
#include "rig/ui_rig.hpp"

#include <catch2/catch_test_macros.hpp>

#include <QAccessible>
#include <QMetaObject>
#include <QQuickItem>
#include <QQuickWindow>
#include <QSignalSpy>
#include <QString>

using namespace ej::ui;
using namespace ej::ui::input;

TEST_CASE("app_menu_bar.menus: File, Edit, View and Help hold the commands of the window", "[ui][app_menu_bar]")
{
    UiRig rig;
    // The menus are read in QML, because their types are private to Qt.
    REQUIRE(load_host(rig, QStringLiteral(R"(
        function texts(menu: int): string {
            const lines = [];
            for (let i = 0; i < bar.menuAt(menu).count; ++i) {
                if (bar.menuAt(menu).itemAt(i).text !== undefined)
                    lines.push(bar.menuAt(menu).itemAt(i).text);
            }
            return lines.join("|");
        }
        function possible(menu: int, line: int): bool { return bar.menuAt(menu).itemAt(line).enabled; }
        function click(menu: int, line: int): void { bar.menuAt(menu).itemAt(line).click(); }
        ShellKeys {
            id: shellKeys
            objectName: "keys"
            ready: true; importReady: true; hasLog: false; canUndo: false; canGoBack: false
            tabs: [{ "label": "Log" }, { "label": "Review" }, { "label": "History" }, { "label": "Settings" }]
        }
        AppMenuBar { id: bar; keys: shellKeys })")) != nullptr);
    QQuickItem* host = require_root(rig);
    REQUIRE(require_item(rig, QStringLiteral("appMenuBar"))->property("count").toInt() == 4);
    const auto texts = [host](int menu)
    {
        QString lines;
        REQUIRE(QMetaObject::invokeMethod(host, "texts", qReturnArg(lines), menu));
        return lines;
    };
    const auto possible = [host](int menu, int line)
    {
        bool enabled = false;
        REQUIRE(QMetaObject::invokeMethod(host, "possible", qReturnArg(enabled), menu, line));
        return enabled;
    };

    // About, Settings and Quit are moved by their names to the menu of the app, so the names must stay as they are.
    CHECK(texts(0) ==
          QStringLiteral("Share Log…|Import Setup…|Export Setup…|About Field Test|Settings…|Quit Field Test"));
    CHECK(texts(1) == QStringLiteral("Undo Last Entry|New Note|Copy Log|Find in Log"));
    CHECK(texts(2).startsWith(QStringLiteral("Log|Review|History")));
    CHECK(texts(3) == QStringLiteral("Field Test Guide"));

    // A command that is not possible now is grey, and one that is sends its signal.
    CHECK_FALSE(possible(0, 0));
    CHECK(possible(2, 1));
    QSignalSpy asked(require_item(rig, QStringLiteral("keys")), SIGNAL(tabRequested(int)));
    REQUIRE(QMetaObject::invokeMethod(host, "click", 2, 1));
    REQUIRE(asked.count() == 1);
    CHECK(asked.at(0).at(0).toInt() == 1);

    // The bar of the system is the one that a screen reader reads: the titles are not in the window a second time.
    QAccessibleInterface* window = QAccessible::queryAccessibleInterface(host->window());
    REQUIRE(window != nullptr);
    for (int index = 0; index < window->childCount(); ++index)
    {
        CHECK(window->child(index)->role() != QAccessible::MenuBar);
    }
}

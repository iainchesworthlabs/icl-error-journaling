// SPDX-License-Identifier: GPL-3.0-or-later
// ShellKeys on its own: each key sends its signal once, and only while its command is possible. What the shell does
// with them is in app_flow_test.cpp.
#include "input_components_support.hpp"
#include "rig/ui_rig.hpp"

#include <catch2/catch_test_macros.hpp>

#include <QQuickItem>
#include <QSignalSpy>

using namespace ej::ui;
using namespace ej::ui::input;

namespace
{

QQuickItem* load_keys(UiRig& rig)
{
    REQUIRE(load_host(rig, QStringLiteral(R"(
        ShellKeys {
            objectName: "keys"
            ready: true; importReady: true; hasLog: true; canUndo: true; canGoBack: true
            tabs: [{ "label": "Log" }, { "label": "Review" }, { "label": "History" }, { "label": "Settings" }]
        })")) != nullptr);
    return require_item(rig, QStringLiteral("keys"));
}

} // namespace

TEST_CASE("shell_keys.commands: each key asks for its command", "[ui][shell_keys][keys]")
{
    struct Command
    {
        Qt::Key m_Key;
        Qt::KeyboardModifiers m_Modifiers;
        const char* m_Signal;
        const char* m_Gate;
    };
    const Command commands[] = {
        {Qt::Key_N, Qt::ControlModifier, SIGNAL(noteRequested()), "ready"},
        {Qt::Key_Z, Qt::ControlModifier, SIGNAL(undoRequested()), "canUndo"},
        {Qt::Key_F, Qt::ControlModifier, SIGNAL(findRequested()), "hasLog"},
        {Qt::Key_C, Qt::ControlModifier | Qt::ShiftModifier, SIGNAL(copyRequested()), "hasLog"},
        {Qt::Key_S, Qt::ControlModifier | Qt::ShiftModifier, SIGNAL(shareRequested()), "hasLog"},
        {Qt::Key_O, Qt::ControlModifier, SIGNAL(importRequested()), "importReady"},
        {Qt::Key_Escape, Qt::NoModifier, SIGNAL(backRequested()), "canGoBack"},
    };
    UiRig rig;
    QQuickItem* keys = load_keys(rig);
    for (const Command& command : commands)
    {
        INFO(command.m_Signal);
        QSignalSpy asked(keys, command.m_Signal);
        rig.key(command.m_Key, command.m_Modifiers);
        CHECK(asked.count() == 1);
        keys->setProperty(command.m_Gate, false);
        rig.key(command.m_Key, command.m_Modifiers);
        CHECK(asked.count() == 1);
        keys->setProperty(command.m_Gate, true);
    }
}

TEST_CASE("shell_keys.tabs: Ctrl and a number is a tab of the bar, and Ctrl and comma is the last one",
          "[ui][shell_keys][keys]")
{
    UiRig rig;
    QQuickItem* keys = load_keys(rig);
    QSignalSpy asked(keys, SIGNAL(tabRequested(int)));
    rig.key(Qt::Key_1, Qt::ControlModifier);
    rig.key(Qt::Key_3, Qt::ControlModifier);
    rig.key(Qt::Key_Comma, Qt::ControlModifier);
    // There is no fifth tab.
    rig.key(Qt::Key_5, Qt::ControlModifier);
    REQUIRE(asked.count() == 3);
    CHECK(asked.at(0).at(0).toInt() == 0);
    CHECK(asked.at(1).at(0).toInt() == 2);
    CHECK(asked.at(2).at(0).toInt() == 3);
}

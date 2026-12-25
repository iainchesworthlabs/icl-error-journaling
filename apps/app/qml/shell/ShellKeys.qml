// SPDX-License-Identifier: GPL-3.0-or-later
pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls.Basic

// What the keys of a computer do in the whole window, one Action for each command: AppMenuBar shows the same actions in the
// menu bar of a Mac, so a key is written down once. The keys are written with Ctrl, which Qt reads as Command on a Mac.
//
// It only says what was asked for. The shell answers each signal, and sets what is possible now.
//
//   ready      the tabs can be used: no sheet, alert, menu, page over the tabs or first setup is in the way
//   importReady  a setup file can be opened, which the first setup allows too
//   hasLog     today's log has an entry to copy or share
//   canUndo    the last entry can be undone (the toast is showing)
//   canGoBack  Escape has somewhere to go
//   tabs       the tabs of the TabBar, in its order; Settings is the last one
Item {
    id: root

    required property bool ready
    required property bool importReady
    required property bool hasLog
    required property bool canUndo
    required property bool canGoBack
    required property var tabs

    // A tab was asked for, by its place in the bar.
    signal tabRequested(int position)
    signal noteRequested
    signal undoRequested
    signal findRequested
    signal copyRequested
    signal shareRequested
    signal importRequested
    signal exportRequested
    signal aboutRequested
    signal guideRequested
    signal backRequested

    readonly property alias firstTab: firstTabAction
    readonly property alias secondTab: secondTabAction
    readonly property alias thirdTab: thirdTabAction
    readonly property alias fourthTab: fourthTabAction
    readonly property alias settings: settingsAction
    readonly property alias note: noteAction
    readonly property alias undo: undoAction
    readonly property alias find: findAction
    readonly property alias copy: copyAction
    readonly property alias share: shareAction
    readonly property alias importSetup: importAction
    readonly property alias exportSetup: exportAction
    readonly property alias about: aboutAction
    readonly property alias guide: guideAction

    // The tab at `position` (0 for the first one).
    component TabAction: Action {
        required property int position

        text: position < root.tabs.length ? root.tabs[position].label : ""
        enabled: root.ready && position < root.tabs.length
        shortcut: "Ctrl+" + (position + 1)
        onTriggered: root.tabRequested(position)
    }

    TabAction {
        id: firstTabAction

        position: 0
    }

    TabAction {
        id: secondTabAction

        position: 1
    }

    TabAction {
        id: thirdTabAction

        position: 2
    }

    TabAction {
        id: fourthTabAction

        position: 3
    }

    // The fifth tab is there with the second board only.
    TabAction {
        position: 4
    }

    Action {
        id: settingsAction

        text: qsTr("Settings…")
        enabled: root.ready
        shortcut: "Ctrl+,"
        onTriggered: root.tabRequested(root.tabs.length - 1)
    }

    Action {
        id: noteAction

        text: qsTr("New Note")
        enabled: root.ready
        shortcut: "Ctrl+N"
        onTriggered: root.noteRequested()
    }

    Action {
        id: undoAction

        text: qsTr("Undo Last Entry")
        enabled: root.ready && root.canUndo
        shortcut: "Ctrl+Z"
        onTriggered: root.undoRequested()
    }

    Action {
        id: findAction

        text: qsTr("Find in Log")
        enabled: root.ready && root.hasLog
        shortcut: "Ctrl+F"
        onTriggered: root.findRequested()
    }

    Action {
        id: copyAction

        text: qsTr("Copy Log")
        enabled: root.ready && root.hasLog
        shortcut: "Ctrl+Shift+C"
        onTriggered: root.copyRequested()
    }

    Action {
        id: shareAction

        text: qsTr("Share Log…")
        enabled: root.ready && root.hasLog
        shortcut: "Ctrl+Shift+S"
        onTriggered: root.shareRequested()
    }

    Action {
        id: importAction

        text: qsTr("Import Setup…")
        enabled: root.importReady
        shortcut: "Ctrl+O"
        onTriggered: root.importRequested()
    }

    Action {
        id: exportAction

        text: qsTr("Export Setup…")
        enabled: root.ready
        onTriggered: root.exportRequested()
    }

    Action {
        id: aboutAction

        text: qsTr("About Field Test")
        enabled: root.ready
        onTriggered: root.aboutRequested()
    }

    Action {
        id: guideAction

        text: qsTr("Field Test Guide")
        onTriggered: root.guideRequested()
    }

    Action {
        enabled: root.canGoBack
        shortcut: "Escape"
        onTriggered: root.backRequested()
    }
}

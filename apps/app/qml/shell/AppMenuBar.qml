// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import QtQuick.Controls.Basic
import ErrorJournalingApp

// The menu bar of a Mac: the actions of ShellKeys, in the menus where a Mac program has them. Qt makes it the system's own
// menu bar there, and moves About, Settings and Quit from the File menu to the menu with the name of the app, by their names.
// The shell makes it only on a system that has such a bar (`menuBarWanted`).
MenuBar {
    id: root

    required property ShellKeys keys

    objectName: "appMenuBar"
    // The person sees the system's bar, and a screen reader reads that one. This item draws nothing on a Mac, so neither it
    // nor its titles are controls of the window.
    Accessible.ignored: true
    delegate: MenuBarItem {
        Accessible.ignored: true
    }

    Menu {
        title: qsTr("File")

        MenuItem {
            action: root.keys.share
        }

        MenuSeparator {}

        MenuItem {
            action: root.keys.importSetup
        }

        MenuItem {
            action: root.keys.exportSetup
        }

        MenuItem {
            action: root.keys.about
        }

        MenuItem {
            action: root.keys.settings
        }

        MenuItem {
            text: qsTr("Quit Field Test")
            onTriggered: Qt.quit()
        }
    }

    Menu {
        title: qsTr("Edit")

        MenuItem {
            action: root.keys.undo
        }

        MenuSeparator {}

        MenuItem {
            action: root.keys.note
        }

        MenuItem {
            action: root.keys.copy
        }

        MenuItem {
            action: root.keys.find
        }
    }

    Menu {
        title: qsTr("View")

        MenuItem {
            action: root.keys.firstTab
        }

        MenuItem {
            action: root.keys.secondTab
        }

        MenuItem {
            action: root.keys.thirdTab
        }

        // With four tabs the fourth is Settings, which has its own place.
        MenuItem {
            action: root.keys.fourthTab
            visible: root.keys.tabs.length > 4
        }
    }

    Menu {
        title: qsTr("Help")

        MenuItem {
            action: root.keys.guide
        }
    }
}

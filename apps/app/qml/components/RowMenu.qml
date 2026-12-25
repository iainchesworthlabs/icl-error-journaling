// SPDX-License-Identifier: GPL-3.0-or-later
pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls.Basic
import ErrorJournalingApp

// The menu of a row, which a right click or the menu key opens on a computer: what a tap on the row does, what its swipe
// shows, and the keys that do the same without the menu. It is the Menu of the Basic style with the look of the app, so the
// arrow keys, Return and Escape work in it, and it closes on a click outside.
//
//     RowMenu { openText: qsTr("Edit"); copyText: qsTr("Copy"); onOpenRequested: ... }
//
//   showCopy   leaves the second item out when false
//   copyKeys   the second item copies, so the keys for a copy are shown beside it
Menu {
    id: root

    required property string openText
    required property string copyText
    required property string deleteText
    property bool showCopy: true
    property bool copyKeys: true

    signal openRequested
    signal copyRequested
    signal deleteRequested

    // One line of the menu: its text, and the keys at the right edge.
    component Line: MenuItem {
        id: line

        property string keys: ""
        property color labelColour: Theme.colour.textPrimary

        implicitWidth: label.implicitWidth + (keyText.visible ? keyText.implicitWidth + Theme.space.screenMargin * 2 : 0) + 2 * Theme.space.sectionGap
        implicitHeight: visible ? Math.max(Theme.size.minTouchTarget, label.implicitHeight + Theme.space.tileGap) : 0
        Accessible.name: line.text

        background: Rectangle {
            radius: Theme.radius.small
            color: line.highlighted ? Theme.colour.primary : "transparent"
        }

        contentItem: Item {
            Text {
                id: label

                textFormat: Text.PlainText
                objectName: "rowMenuLabel"
                x: Theme.space.tileGap / 2
                anchors.verticalCenter: parent.verticalCenter
                color: line.highlighted ? Theme.colour.textOnPrimary : line.labelColour
                font: Theme.font.messageText.font
                text: line.text
                Accessible.ignored: true
            }

            Text {
                id: keyText

                textFormat: Text.PlainText
                objectName: "rowMenuKeys"
                x: parent.width - width - Theme.space.tileGap / 2
                anchors.verticalCenter: parent.verticalCenter
                visible: line.keys.length > 0
                color: line.highlighted ? Theme.colour.textOnPrimary : Theme.colour.textSecondary
                font: Theme.font.caption.font
                text: line.keys
                Accessible.ignored: true
            }
        }
    }

    objectName: "rowMenu"
    // The app's own look on every system, not the menu of the system.
    popupType: Popup.Item
    modal: true
    dim: false
    padding: Theme.space.tileGap / 2
    margins: Theme.space.tileGap
    width: Math.max(Theme.size.tileWidth * 2, contentWidth + 2 * padding)
    contentWidth: Math.max(openItem.implicitWidth, copyItem.implicitWidth, deleteItem.implicitWidth)

    // The names of the keys as this system writes them. They are read and never act: the row hears the keys itself.
    Shortcut {
        id: copyShortcut

        enabled: false
        sequences: [StandardKey.Copy]
    }

    Shortcut {
        id: deleteShortcut

        enabled: false
        sequence: "Del"
    }

    Shortcut {
        id: openShortcut

        enabled: false
        sequence: "Enter"
    }

    background: Item {
        Shadow {
            anchors.fill: parent
            radius: Theme.radius.groupedList
            token: Theme.shadow.toast
        }

        Rectangle {
            anchors.fill: parent
            radius: Theme.radius.groupedList
            color: Theme.colour.surfaceRaised
            border.width: Theme.border.hairline
            border.color: Theme.colour.border
        }
    }

    Line {
        id: openItem

        objectName: "rowMenuOpen"
        text: root.openText
        keys: openShortcut.nativeText
        onTriggered: root.openRequested()
    }

    Line {
        id: copyItem

        objectName: "rowMenuCopy"
        text: root.copyText
        visible: root.showCopy
        keys: root.copyKeys ? copyShortcut.nativeText : ""
        onTriggered: root.copyRequested()
    }

    MenuSeparator {
        padding: Theme.space.tileGap / 2

        contentItem: Rectangle {
            implicitHeight: Theme.border.hairline
            color: Theme.colour.divider
        }
    }

    Line {
        id: deleteItem

        objectName: "rowMenuDelete"
        text: root.deleteText
        labelColour: Theme.colour.destructive
        keys: deleteShortcut.nativeText
        onTriggered: root.deleteRequested()
    }
}

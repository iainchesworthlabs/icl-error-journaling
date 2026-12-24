// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import ErrorJournalingApp

// The line round the control that has the keyboard focus, on a computer or on a tablet with a keyboard. A finger or a mouse
// gives a control no focus, so the line is seen only by a person who uses the keys. It is a drawing: it takes no touch and has
// no name, because a screen reader has a cursor of its own.
//
//     FocusRing { anchors.fill: parent; shown: root.activeFocus }
//
//   shown   the control has the focus (its `activeFocus`)
//   reach   how far outside the item that it fills the line is drawn; 0 for a control that has no room round it
Rectangle {
    id: root

    required property bool shown
    property real reach: 0

    objectName: "focusRing"
    anchors.margins: -reach
    visible: shown
    radius: Theme.radius.small
    color: "transparent"
    border.width: Theme.border.otherWidth * 2
    border.color: Theme.colour.primaryText
    Accessible.ignored: true
}

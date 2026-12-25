// SPDX-License-Identifier: GPL-3.0-or-later
pragma ComponentBehavior: Bound
import QtQuick
import ErrorJournalingApp

// The line round the control that has the keyboard focus, on a computer or on a tablet with a keyboard. A finger or a mouse
// gives a control no focus, so the line is seen only by a person who uses the keys. For that reason it is not an item: it makes
// the line in its target when it is shown and removes it after, so that a screen has no more items than before (perf.scene).
// The line is a drawing: it takes no touch and has no name, because a screen reader has a cursor of its own.
//
//     FocusRing { target: button; shown: button.activeFocus }
//
//   target   the control that the line is round
//   shown    the control has the focus (its `activeFocus`)
//   reach    how far outside the target the line is drawn; 0 for a control that has no room round it
QtObject {
    id: root

    required property Item target
    required property bool shown
    property real reach: 0
    property real radius: Theme.radius.small

    // The line, or null while nothing is shown.
    property Rectangle line: null

    readonly property Component maker: Component {
        Rectangle {
            objectName: "focusRing"
            anchors.fill: parent
            anchors.margins: -root.reach
            z: 2
            radius: root.radius
            color: "transparent"
            border.width: Theme.border.otherWidth * 2
            border.color: Theme.colour.primaryText
            Accessible.ignored: true
        }
    }

    function update(): void {
        if (root.line !== null) {
            // It goes from the screen now, and is deleted a little later.
            root.line.parent = null;
            root.line.destroy();
            root.line = null;
        }
        if (root.shown && root.target !== null)
            root.line = root.maker.createObject(root.target) as Rectangle;
    }

    onShownChanged: root.update()
    onTargetChanged: root.update()
    Component.onCompleted: root.update()
}

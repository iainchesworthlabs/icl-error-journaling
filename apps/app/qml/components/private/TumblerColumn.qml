// SPDX-License-Identifier: GPL-3.0-or-later
pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls.Basic
import ErrorJournalingApp

// One column of TimeTumbler and DateTumbler: a small heading over a Basic Tumbler with its look replaced. The columns have
// no fill of their own; the tumbler that holds them draws the card and the selection band.
//
// VoiceOver: a column is an adjustable item (a spin box). Swipe up or down changes it by one, and it reads its heading and its
// value.
//
// This file is a part of the tumblers and is tested through them.
Item {
    id: column

    required property string heading
    required property real rowHeight
    required property int visibleCount
    required property real columnWidth
    property bool wrap: true
    readonly property real headingHeight: label.height
    property alias model: tumbler.model
    property alias currentIndex: tumbler.currentIndex

    signal moved

    // Show an index in the middle at once, without the spin that setting `currentIndex` makes.
    function jumpTo(index: int): void {
        tumbler.currentIndex = index;
        tumbler.positionViewAtIndex(index, Tumbler.Center);
    }

    width: columnWidth
    height: label.height + tumbler.height

    Text {
        id: label

        textFormat: Text.PlainText
        width: parent.width
        height: implicitHeight + Theme.space.tileGap / 2
        horizontalAlignment: Text.AlignHCenter
        color: Theme.colour.textSecondary
        font: Theme.font.sectionLabel.font
        text: column.heading.toLocaleUpperCase()
        wrapMode: Text.WordWrap
        Accessible.ignored: true
    }

    Tumbler {
        id: tumbler

        objectName: column.heading
        y: label.height
        width: parent.width
        height: column.rowHeight * column.visibleCount
        visibleItemCount: column.visibleCount
        wrap: column.wrap
        activeFocusOnTab: true

        Accessible.role: Accessible.SpinBox
        Accessible.name: column.heading
        Accessible.description: tumbler.count > 0 ? String(tumbler.model[tumbler.currentIndex]) : ""
        Accessible.focusable: true
        Accessible.onIncreaseAction: tumbler.step(1)
        Accessible.onDecreaseAction: tumbler.step(-1)

        // One notch up or down, as VoiceOver's swipe does.
        function step(delta: int): void {
            const next = tumbler.currentIndex + delta;
            if (tumbler.wrap)
                tumbler.currentIndex = (next + tumbler.count) % tumbler.count;
            else
                tumbler.currentIndex = Math.max(0, Math.min(tumbler.count - 1, next));
        }

        onCurrentIndexChanged: column.moved()

        delegate: Text {
            required property var modelData
            required property int index

            textFormat: Text.PlainText
            // The row in the band: the current index, which the Tumbler moves as the column turns.
            readonly property bool selected: index === tumbler.currentIndex

            objectName: "tumblerRow"
            horizontalAlignment: Text.AlignHCenter
            verticalAlignment: Text.AlignVCenter
            color: selected ? Theme.colour.textPrimary : Theme.colour.textSecondary
            font: selected ? Theme.font.tumblerSelected.font : Theme.font.tumbler.font
            text: String(modelData)
            Accessible.ignored: true
        }
    }
}

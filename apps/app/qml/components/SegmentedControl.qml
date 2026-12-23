// SPDX-License-Identifier: GPL-3.0-or-later
pragma ComponentBehavior: Bound
import QtQuick
import ErrorJournalingApp

// A few choices side by side, one of them selected: "7 days", "30 days", "All" (Error counts, Export as CSV). The selected one has a
// raised fill, a tick and heavier text, so the state is never colour alone. A `currentIndex` of -1 (or any index past the last)
// selects none.
//
// With large text, when a word of a choice is wider than its share of the control, the choices go one under the other.
//
// The control does not select by itself. It emits `selected(index)` and the screen sets `currentIndex`. Each choice is a radio
// button to a screen reader, in a group with `accessibleName`.
Item {
    id: root

    required property var labels
    required property int currentIndex
    required property string accessibleName

    readonly property real edge: Theme.border.hairline * 2

    // The widest word of the choices, in the heavier text of the selected one. Text that wraps cannot be narrower.
    readonly property real widestWord: {
        let widest = 0;
        for (let i = 0; i < words.count; ++i) {
            const word = words.itemAt(i);
            if (word !== null)
                widest = Math.max(widest, word.implicitWidth);
        }
        return widest;
    }
    readonly property real tickWidth: Theme.size.badge * 7 / 12
    readonly property real tickGap: Theme.space.tileGap * 0.75
    readonly property real share: (width - edge) / Math.max(1, labels.length) - edge
    readonly property bool stacked: widestWord > share - Theme.space.tileGap - tickWidth - tickGap

    signal selected(int index)

    implicitWidth: Theme.frame.width - 2 * Theme.space.screenMargin
    implicitHeight: row.height + 2 * edge
    width: parent ? parent.width : implicitWidth

    Accessible.role: Accessible.Grouping
    Accessible.name: root.accessibleName

    Rectangle {
        anchors.fill: parent
        radius: Theme.radius.small
        color: Theme.colour.searchBackground
    }

    // Not shown: they only measure the words.
    Repeater {
        id: words

        model: root.labels.join(" ").split(" ")

        Text {
            required property string modelData

            visible: false
            font: Theme.font.bodySmall.selectedFont
            text: modelData
            textFormat: Text.PlainText
            Accessible.ignored: true
        }
    }

    Grid {
        id: row

        columns: root.stacked ? 1 : Math.max(1, root.labels.length)
        x: root.edge
        y: root.edge
        spacing: root.edge

        Repeater {
            id: choices

            model: root.labels

            Choice {
                id: choice

                required property int index
                required property string modelData

                readonly property bool current: index === root.currentIndex

                wantedHeight: Math.max(Theme.size.minTouchTarget, label.implicitHeight + Theme.space.tileGap)

                objectName: "segment"
                width: root.stacked ? root.width - 2 * root.edge : root.share
                height: {
                    let highest = wantedHeight;
                    for (let i = 0; i < choices.count; ++i) {
                        const other = choices.itemAt(i) as Choice;
                        if (other !== null)
                            highest = Math.max(highest, other.wantedHeight);
                    }
                    return highest;
                }
                activeFocusOnTab: true

                Accessible.role: Accessible.RadioButton
                Accessible.name: choice.modelData
                Accessible.checkable: true
                Accessible.checked: choice.current
                Accessible.focusable: true
                Accessible.onPressAction: root.selected(choice.index)

                Rectangle {
                    objectName: "segmentFill"
                    anchors.fill: parent
                    radius: Theme.radius.small - root.edge
                    color: choice.current ? Theme.colour.surfaceRaised : tap.pressed ? Theme.colour.primaryTint : "transparent"
                    border.width: choice.activeFocus ? root.edge : 0
                    border.color: Theme.colour.primaryText
                }

                Row {
                    anchors.centerIn: parent
                    spacing: tick.visible ? root.tickGap : 0

                    Icon {
                        id: tick

                        objectName: "segmentTick"
                        anchors.verticalCenter: parent.verticalCenter
                        visible: choice.current
                        kind: "check"
                        size: root.tickWidth
                        strokeWidth: Theme.border.otherWidth * 2
                        colour: Theme.colour.primaryText
                    }

                    Text {
                        id: label

                        objectName: "segmentLabel"
                        anchors.verticalCenter: parent.verticalCenter
                        width: Math.min(implicitWidth, choice.width - Theme.space.tileGap - (tick.visible ? tick.width + parent.spacing : 0))
                        horizontalAlignment: Text.AlignHCenter
                        color: choice.current ? Theme.colour.primaryText : Theme.colour.textPrimary
                        font: choice.current ? Theme.font.bodySmall.selectedFont : Theme.font.bodySmall.font
                        text: choice.modelData
                        textFormat: Text.PlainText
                        wrapMode: Text.WordWrap
                        Accessible.ignored: true
                    }
                }

                TapHandler {
                    id: tap

                    onTapped: root.selected(choice.index)
                }

                Keys.onReturnPressed: root.selected(choice.index)
                Keys.onSpacePressed: root.selected(choice.index)
            }
        }
    }

    component Choice: Item {
        // The choices are as high as the highest, so that the raised fill always fills the track.
        required property real wantedHeight
    }
}

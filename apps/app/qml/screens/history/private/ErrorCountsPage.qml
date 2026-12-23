// SPDX-License-Identifier: GPL-3.0-or-later
pragma ComponentBehavior: Bound
import QtQuick
import ErrorJournalingApp

// Error counts (docs/plan/v1.1.md, item 2; ErrorCounts.dc.html): how many errors of each type there were over the last 7 days,
// the last 30 days or all days, the most frequent first. A page of the History screen, tested through it.
//
//   counts      the ErrorCountsModel (range, totalText, daysText, failed, refresh; rows with name, count and colourSlot)
//
// The page reads the logs again each time it is made.
SettingsPage {
    id: root

    required property var counts

    signal closeRequested

    title: qsTr("Error counts")
    leadingText: qsTr("History")
    onLeadingTriggered: closeRequested()
    Component.onCompleted: root.counts.refresh()

    SegmentedControl {
        objectName: "countsRange"
        accessibleName: qsTr("Days")
        labels: [qsTr("7 days"), qsTr("30 days"), qsTr("All")]
        currentIndex: root.counts.range
        onSelected: index => root.counts.range = index
    }

    Banner {
        objectName: "countsFailed"
        visible: root.counts.failed
        width: parent.width
        title: qsTr("The logs could not be read")
        message: qsTr("Nothing was changed. Close this page and open it again.")
        tone: Banner.Error
        closable: false
    }

    Column {
        id: totals

        x: Theme.space.tileGap / 2
        width: parent.width - 2 * x
        visible: root.counts.totalText.length > 0
        topPadding: Theme.space.tileGap / 2
        spacing: Theme.border.hairline * 2
        Accessible.role: Accessible.StaticText
        Accessible.name: qsTr("%1, %2").arg(root.counts.totalText).arg(root.counts.daysText)

        Text {
            objectName: "countsTotal"
            width: parent.width
            color: Theme.colour.textPrimary
            font: Theme.font.headerUnit.font
            text: root.counts.totalText
            textFormat: Text.PlainText
            wrapMode: Text.WordWrap
            Accessible.ignored: true
        }

        Text {
            objectName: "countsDays"
            width: parent.width
            color: Theme.colour.textSecondary
            font: Theme.font.bodySmall.font
            text: root.counts.daysText
            textFormat: Text.PlainText
            wrapMode: Text.WordWrap
            Accessible.ignored: true
        }
    }

    Rectangle {
        objectName: "countsCard"
        visible: list.count > 0
        width: parent.width
        height: rows.height
        radius: Theme.radius.groupedList
        color: Theme.colour.surface

        Column {
            id: rows

            width: parent.width

            Repeater {
                id: list

                model: root.counts

                Item {
                    id: row

                    required property int index
                    required property string name
                    required property int count
                    required property int colourSlot

                    objectName: "countRow"
                    width: rows.width
                    height: Math.max(Theme.size.listRowHeight, label.implicitHeight + Theme.space.sectionGap)
                    Accessible.role: Accessible.StaticText
                    Accessible.name: qsTr("%1, %2").arg(row.name).arg(row.count)

                    Rectangle {
                        id: swatch

                        objectName: "countSwatch"
                        x: Theme.space.rowPadding
                        y: (parent.height - height) / 2
                        width: Theme.size.badge * 3 / 4
                        height: width
                        radius: Theme.border.otherWidth * 2
                        color: row.colourSlot > 0 ? Theme.tileColour(row.colourSlot) : Theme.colour.swatch
                        border.width: Theme.border.hairline
                        border.color: Theme.colour.border
                    }

                    Text {
                        id: label

                        objectName: "countName"
                        x: swatch.x + swatch.width + Theme.space.sectionGap
                        y: (parent.height - height) / 2
                        width: number.x - x - Theme.space.sectionGap
                        color: Theme.colour.textPrimary
                        font: Theme.font.body.font
                        text: row.name
                        textFormat: Text.PlainText
                        wrapMode: Text.WordWrap
                        Accessible.ignored: true
                    }

                    Text {
                        id: number

                        objectName: "countNumber"
                        x: parent.width - width - Theme.space.rowPadding
                        y: (parent.height - height) / 2
                        color: Theme.colour.textPrimary
                        font: Theme.font.body.selectedFont
                        text: String(row.count)
                        textFormat: Text.PlainText
                        Accessible.ignored: true
                    }

                    Rectangle {
                        visible: row.index < list.count - 1
                        anchors.bottom: parent.bottom
                        width: parent.width
                        height: Theme.border.hairline
                        color: Theme.colour.divider
                    }
                }
            }
        }
    }

    Text {
        objectName: "countsNote"
        x: Theme.space.tileGap / 2
        width: parent.width - 2 * x
        color: Theme.colour.textSecondary
        font: Theme.font.footnote.font
        lineHeightMode: Text.FixedHeight
        lineHeight: Theme.font.footnote.linePitch
        text: qsTr("Notes, observations and deleted entries are not counted. A type with no errors on these days is not in the list.")
        wrapMode: Text.WordWrap
        Accessible.role: Accessible.StaticText
        Accessible.name: text
    }
}

// SPDX-License-Identifier: GPL-3.0-or-later
pragma ComponentBehavior: Bound
import QtQuick
import ErrorJournalingApp

// The share sheet of a system that has none for desktop programs (Windows and Linux): copy the text, or save it as a file.
// A phone and a Mac show the system's own.
//
//     ShareSheet { title: qsTr("Share log"); onCopyRequested: ...; onSaveRequested: ... }
Sheet {
    id: root

    property string title: qsTr("Share log")

    signal copyRequested
    signal saveRequested

    accessibleName: root.title
    detent: Sheet.Content
    contentImplicitHeight: bar.height + rows.height + 2 * Theme.space.sectionGap

    Item {
        anchors.fill: parent

        NavBar {
            id: bar

            objectName: "shareSheetBar"
            width: parent.width
            inSheet: true
            title: root.title
            trailingText: qsTr("Cancel")
            onTrailingTriggered: root.close()
        }

        GroupedList {
            id: rows

            x: Theme.space.screenMargin
            y: bar.height + Theme.space.sectionGap
            width: parent.width - 2 * x

            ListRow {
                objectName: "shareSheetCopy"
                text: qsTr("Copy the text")
                leadingIcon: "copy"
                minimumHeight: Theme.size.rowHeightAction
                onActivated: root.copyRequested()
            }

            ListRow {
                objectName: "shareSheetSave"
                text: qsTr("Save as a text file")
                leadingIcon: "file"
                minimumHeight: Theme.size.rowHeightAction
                onActivated: root.saveRequested()
            }
        }
    }
}

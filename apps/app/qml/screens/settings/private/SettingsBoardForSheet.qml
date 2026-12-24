// SPDX-License-Identifier: GPL-3.0-or-later
pragma ComponentBehavior: Bound
import QtQuick
import ErrorJournalingApp

// The sheet that selects whose board Settings shows and changes (docs/plan/v1.1.md, item 8; design BoardLocations): the board
// of all locations, or the one of a location. A row says whether the location has a board of its own, and whether it is the
// location in Today's details. A tap selects the row at once (`settings.boardLocation`), and Done closes the sheet.
//
// To select a location changes nothing in the setup: it gets a board of its own with the first change to a tile.
//
// This file is a part of SettingsScreen and is tested through it.
Sheet {
    id: root

    required property var settings
    // The location in Today's details, or "" for none.
    property string currentLocationId: ""

    function detailOf(locationId: string, hasBoard: bool): string {
        const board = hasBoard ? qsTr("Has its own board") : qsTr("Uses the board for all locations");
        return locationId === root.currentLocationId ? qsTr("%1. You are here today").arg(board) : board;
    }

    accessibleName: qsTr("Board for")
    detent: Sheet.Content
    contentImplicitHeight: bar.height + list.height + Theme.space.screenMargin

    Item {
        anchors.fill: parent

        NavBar {
            id: bar

            objectName: "boardForBar"
            width: parent.width
            inSheet: true
            title: qsTr("Board for")
            trailingText: qsTr("Done")
            onTrailingTriggered: root.close()
        }

        Flickable {
            id: flick

            objectName: "boardForFlickable"
            y: bar.height
            width: parent.width
            height: parent.height - y
            contentWidth: width
            contentHeight: list.height + Theme.space.screenMargin
            boundsBehavior: Flickable.StopAtBounds
            clip: true

            GroupedList {
                id: list

                x: Theme.space.screenMargin
                width: flick.width - 2 * x
                surface: Theme.colour.surfaceRaised
                footer: qsTr("The Log screen shows the board of the location in Today’s details. The error types are the same everywhere, so counts do not change.")

                ListRow {
                    objectName: "boardForAll"
                    text: qsTr("All locations")
                    detail: qsTr("Used where a location has no board of its own")
                    checkable: true
                    checked: root.settings.boardLocation.length === 0
                    labelFont: checked ? Theme.font.body.selectedFont : Theme.font.body.font
                    onActivated: root.settings.boardLocation = ""
                }

                Repeater {
                    model: root.settings.locations

                    delegate: ListRow {
                        id: row

                        required property string locationId
                        required property string name
                        required property bool hasBoard

                        objectName: "boardFor_" + row.locationId
                        text: row.name
                        detail: root.detailOf(row.locationId, row.hasBoard)
                        checkable: true
                        checked: row.locationId === root.settings.boardLocation
                        labelFont: checked ? Theme.font.body.selectedFont : Theme.font.body.font
                        onActivated: root.settings.boardLocation = row.locationId
                    }
                }
            }
        }
    }
}

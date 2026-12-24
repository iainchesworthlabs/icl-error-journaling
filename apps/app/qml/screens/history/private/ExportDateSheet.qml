// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import ErrorJournalingApp

// The first or the last date of the CSV export, in a sheet over the page. A part of the History screen, tested through it.
//
//   csv     the CsvExportModel, or null where there is no export
//   first   true for From, false for To
//
// Cancel leaves the date as it was. Done, and every other way of closing the sheet, sets it: the model keeps the two dates in
// order and between the first log and today.
Sheet {
    id: root

    required property var csv
    property bool first: true
    property string picked

    readonly property int firstYear: csv !== null ? Number(csv.firstDate.slice(0, 4)) : 2000
    readonly property int lastYear: csv !== null ? Number(csv.lastDate.slice(0, 4)) : 2000

    function show(isFirst: bool): void {
        root.first = isFirst;
        root.picked = isFirst ? root.csv.fromDate : root.csv.toDate;
        root.open();
    }

    accessibleName: root.first ? qsTr("From") : qsTr("To")
    detent: Sheet.Content
    contentImplicitHeight: nav.implicitHeight + tumbler.implicitHeight
    onClosed: {
        if (root.picked.length === 0)
            return;
        if (root.first)
            root.csv.fromDate = root.picked;
        else
            root.csv.toDate = root.picked;
        root.picked = "";
    }

    Item {
        anchors.fill: parent

        NavBar {
            id: nav

            width: parent.width
            inSheet: true
            title: root.accessibleName
            leadingText: qsTr("Cancel")
            trailingText: qsTr("Done")
            onLeadingTriggered: {
                root.picked = "";
                root.close();
            }
            onTrailingTriggered: root.close()
        }

        DateTumbler {
            id: tumbler

            objectName: "exportDateTumbler"
            x: Theme.space.screenMargin
            y: nav.height
            width: parent.width - 2 * Theme.space.screenMargin
            accessibleName: root.accessibleName
            // The range of years reaches the date shown: 30 days back can be before the first log.
            firstYear: root.csv !== null ? Math.min(root.firstYear, Number(root.csv.fromDate.slice(0, 4))) : root.firstYear
            lastYear: root.lastYear
            date: root.picked
            onDateEdited: date => root.picked = date
        }
    }
}

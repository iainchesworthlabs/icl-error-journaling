// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import ErrorJournalingApp

// Export as CSV (docs/plan/v1.1.md, item 2; ExportCsv.dc.html): the range of dates, what the file has in it, and Share. A page of
// the History screen, tested through it.
//
//   csv                 the CsvExportModel (range, the two dates, summaryText, ready, exportFile, exportFinished)
//   exportPreferences   how a person's name is written (`nameExport`). Null leaves the Names of people row out, as it is when
//                       the Observations board is off.
//
// The From and To rows ask History for its date sheet, because a sheet belongs to the window's SheetHost.
SettingsPage {
    id: root

    required property var csv
    property var exportPreferences: null

    readonly property string nameLevel: exportPreferences !== null ? exportPreferences.nameExport : ""
    property bool failed: false

    signal closeRequested
    signal fromRequested
    signal toRequested
    signal namesRequested

    title: qsTr("Export as CSV")
    leadingText: qsTr("History")
    onLeadingTriggered: closeRequested()
    Component.onCompleted: root.csv.refresh()

    function shareFile(): void {
        root.failed = false;
        // An iPad shows the share sheet as a popover that points at the button.
        const at = shareButton.mapToItem(null, 0, 0);
        root.csv.setAnchor(at.x, at.y, shareButton.width, shareButton.height);
        root.csv.exportFile();
    }

    Connections {
        target: root.csv

        function onExportFinished(outcome: string): void {
            root.failed = outcome === "failed";
        }

        function onRefreshFailed(): void {
            root.failed = true;
        }
    }

    SegmentedControl {
        objectName: "csvRange"
        accessibleName: qsTr("Days")
        labels: [qsTr("7 days"), qsTr("30 days"), qsTr("All")]
        currentIndex: root.csv.range
        onSelected: index => root.csv.range = index
    }

    GroupedList {
        width: parent.width
        footer: root.csv.summaryText

        ListRow {
            objectName: "csvFrom"
            text: qsTr("From")
            value: root.csv.fromText
            showChevron: true
            onActivated: root.fromRequested()
        }

        ListRow {
            objectName: "csvTo"
            text: qsTr("To")
            value: root.csv.toText
            showChevron: true
            onActivated: root.toRequested()
        }
    }

    GroupedList {
        width: parent.width
        visible: root.exportPreferences !== null
        title: qsTr("In the file")

        ListRow {
            objectName: "csvNames"
            text: qsTr("Names of people")
            value: root.nameLevel === "full" ? qsTr("Full name") : root.nameLevel === "hidden" ? qsTr("Someone") : qsTr("Initials")
            showChevron: true
            onActivated: root.namesRequested()
        }
    }

    Text {
        objectName: "csvNote"
        x: Theme.space.tileGap / 2
        width: parent.width - 2 * x
        color: Theme.colour.textSecondary
        font: Theme.font.footnote.font
        lineHeightMode: Text.FixedHeight
        lineHeight: Theme.font.footnote.linePitch
        text: qsTr("There is one row for each entry. It has the date, the time, the kind of entry, its type, the text of the line, the note, the unit, the location and the software version. A spreadsheet can open the file.")
        wrapMode: Text.WordWrap
        Accessible.role: Accessible.StaticText
        Accessible.name: text
    }

    Banner {
        objectName: "csvFailed"
        visible: root.failed
        width: parent.width
        title: qsTr("The file was not shared")
        message: qsTr("Nothing was changed. Try again.")
        tone: Banner.Error
        onCloseRequested: root.failed = false
    }

    PrimaryButton {
        id: shareButton

        objectName: "csvShare"
        width: parent.width
        text: root.csv.exporting ? qsTr("Making the file…") : qsTr("Share CSV file")
        iconKind: "share"
        enabled: root.csv.ready
        onClicked: root.shareFile()
    }
}

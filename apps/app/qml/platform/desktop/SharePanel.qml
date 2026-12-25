// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import QtCore
import QtQuick.Dialogs
import ErrorJournalingApp

// What a share shows on Windows and Linux: the share sheet for a text, and the system's save window for a file or for
// "Save as a text file". It answers the ShareDesk. On a Mac and on a phone `desk` is null and the system has its own.
Item {
    id: root

    // The ShareDesk: `asked`, `copy`, `saveTo`, `cancel`.
    property var desk: null

    // For the SheetHost that holds the panel.
    readonly property bool isOpen: sheet.isOpen
    // The name that the save window offers, and whether it is for a text.
    property string fileName: ""
    property bool forText: true
    // A row of the sheet was selected, so the close of the sheet is not a cancel.
    property bool answered: false

    function askWhere(): void {
        saveDialog.selectedFile = saveDialog.currentFolder + "/" + root.fileName;
        saveDialog.open();
    }

    // What the save window does when it ends; also how a test ends it.
    function receivePlace(place: url): void {
        root.desk.saveTo(place);
    }

    function receiveNoPlace(): void {
        root.desk.cancel();
    }

    anchors.fill: parent

    Connections {
        function onAsked(isText: bool, fileName: string): void {
            root.fileName = fileName;
            root.forText = isText;
            root.answered = false;
            if (isText)
                sheet.open();
            else
                root.askWhere();
        }

        target: root.desk
    }

    ShareSheet {
        id: sheet

        objectName: "shareSheet"
        onCopyRequested: {
            root.answered = true;
            sheet.close();
            root.desk.copy();
        }
        onSaveRequested: {
            root.answered = true;
            sheet.close();
            root.askWhere();
        }
        onClosed: {
            if (!root.answered)
                root.desk.cancel();
        }
    }

    FileDialog {
        id: saveDialog

        objectName: "shareSaveDialog"
        title: root.forText ? qsTr("Save the log") : qsTr("Save the file")
        fileMode: FileDialog.SaveFile
        nameFilters: root.forText ? [qsTr("Text files (*.txt)")] : [qsTr("CSV files (*.csv)")]
        defaultSuffix: root.forText ? "txt" : "csv"
        currentFolder: StandardPaths.writableLocation(StandardPaths.DocumentsLocation)
        onAccepted: root.receivePlace(saveDialog.selectedFile)
        onRejected: root.receiveNoPlace()
    }
}

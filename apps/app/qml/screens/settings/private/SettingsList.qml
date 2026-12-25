// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import ErrorJournalingApp

// The Settings list (Stage 4, package 4.12; PRF-01 to 07, 10): the miniature board on top of it and, under the board, the
// rows. The board is MiniBoard over `settings.boardLayout`; a move it asks for goes to `settings.moveBoardTile` and the
// choice of a type for a tile is the screen's (`replaceRequested`), which opens the picker and calls
// `settings.assignBoardTile`. Change error type in the panel of a selected tile and a tap on an empty tile both ask for it;
// an empty tile has no type, so its `typeId` is empty. The rows that open an editor of the lists emit a signal and the shell shows the editor
// (package 4.13); the others open a page of this screen.
//
// A refusal of the model, a write that failed and a setup that could not be read are shown inline, above the board.
// While the setup is being read (`settings.loading`) the page shows its skeleton and offers nothing.
//
// This file is a part of SettingsScreen and is tested through it.
SettingsPage {
    id: root

    required property var settings
    // BoardState, for the Second board group: `interactionsEnabled`. Null leaves the group out.
    property var boards: null
    property var exportPreferences: null
    // Whether the About row is there: the About model is given. The screen sets it from `about`.
    property bool aboutAvailable: false

    signal errorTypesRequested
    signal interactionTypesRequested
    signal peopleRequested
    signal templatesRequested
    signal locationsRequested
    signal unitEnvironmentsRequested
    signal testerRequested
    signal unitPrefixRequested
    signal errorPrefixRequested
    signal timeFormatRequested
    // The Board for row was tapped: the sheet that selects the location whose board is shown.
    signal boardLocationRequested
    // The Names in shared logs row was tapped.
    signal namesRequested
    signal importExportRequested
    signal aboutRequested
    signal quickHelpRequested
    // The help button of the title bar was activated: the id of the topic (HelpTopics).
    signal helpTopicRequested(string topic)
    // A row of the Help group that opens a page of the guide: its address.
    signal guideRequested(string url)
    // A tile of the board is to get another type: its position (1 to 11) and the type it has now.
    signal replaceRequested(int position, string typeId)

    // The last refusal or failure, in the model's words. Empty for none.
    property string message: ""
    // A tile that was asked to move, and where it should arrive: the selection goes with it when the model has moved it.
    // MiniBoard follows a tile that the model moves while the request is being made; SettingsModel moves it when the save
    // has finished, so the screen follows it then.
    property string followTypeId: ""
    property int followPosition: 0
    readonly property bool loading: settings.loading

    // Shows what a call of `settings` answered: "" is success and clears an earlier message.
    function show(answer: string): void {
        message = answer;
        if (answer.length > 0)
            followTypeId = "";
    }

    // Asks for a move, and remembers which tile it was if it is the selected one.
    function move(fromPosition: int, toPosition: int): void {
        if (board.selectedPosition === fromPosition) {
            followTypeId = board.tileItem(fromPosition - 1).typeId;
            followPosition = toPosition;
        }
        show(settings.moveBoardTile(fromPosition, toPosition));
    }

    // The board changed: if the tile that was asked to move has arrived, the selection moves to it.
    function followSelected(): void {
        if (followTypeId.length === 0)
            return;
        const arrived = board.tileItem(followPosition - 1);
        if (arrived && arrived.typeId === followTypeId) {
            board.selectedPosition = followPosition;
            followTypeId = "";
        }
    }

    // The words of the level of a name in text that leaves the device.
    function nameLevelText(level: string): string {
        if (level === "full")
            return qsTr("Full name");
        if (level === "hidden")
            return qsTr("Someone");
        return qsTr("Initials");
    }

    // The row of the time format says what the format is.
    function timeFormatText(style: string, seconds: bool): string {
        if (style === "12h")
            return seconds ? qsTr("12-hour with seconds") : qsTr("12-hour");
        return seconds ? qsTr("24-hour with seconds") : qsTr("24-hour");
    }

    title: qsTr("Settings")
    helpName: qsTr("Help with the board layout")
    onHelpRequested: helpTopicRequested("board")
    scrollable: !board.dragging
    // BoardSettings: 8 pt above the title and 16 pt between it and "YOUR BOARD" (8 of them are the NavBar's own).
    topGap: Theme.space.tileGap
    bodyGap: Theme.space.tileGap

    Connections {
        target: root.settings

        function onWriteFailed(operation: string, text: string): void {
            root.show(Words.forInput(text));
        }
    }

    // Another board: no tile of it is selected yet.
    Connections {
        target: root.settings

        property string shownLocation: root.settings.boardLocation

        function onBoardLocationChanged(): void {
            if (shownLocation === root.settings.boardLocation)
                return;
            shownLocation = root.settings.boardLocation;
            root.followTypeId = "";
            board.selectedPosition = 0;
        }
    }

    Connections {
        target: root.settings.boardLayout

        // After the board has taken the change, so the tile it arrives on has its new type.
        function onDataChanged(): void {
            Qt.callLater(root.followSelected);
        }
    }

    Banner {
        objectName: "settingsMessage"
        width: parent.width
        visible: root.message.length > 0
        title: root.message
        tone: Banner.Error
        onCloseRequested: root.show("")
    }

    Banner {
        objectName: "settingsLoadProblem"
        width: parent.width
        visible: root.settings.loadProblem.length > 0
        title: qsTr("The app could not use your saved setup")
        message: root.settings.loadProblem
        tone: Banner.Warning
        closable: false
    }

    SettingsSkeleton {
        objectName: "settingsSkeleton"
        width: parent.width
        visible: root.loading
    }

    Column {
        id: loaded

        // The spacing is the design's own, item by item (BoardSettings, BoardLayoutSelected): the gaps are set below.
        width: parent.width
        visible: !root.loading
        spacing: 0

        Text {
            textFormat: Text.PlainText
            x: Theme.space.tileGap / 2
            width: parent.width - 2 * x
            color: Theme.colour.textSecondary
            font: Theme.font.sectionLabel.font
            text: qsTr("Your board").toLocaleUpperCase()
            wrapMode: Text.WordWrap
            Accessible.ignored: true
        }

        Item {
            width: parent.width
            height: Theme.space.tileGap
        }

        // Which board this is: the one of all locations, or the one of a location (docs/plan/v1.1.md, item 8). With no
        // locations there is only one board, and no row.
        GroupedList {
            objectName: "settingsBoardForGroup"
            width: parent.width
            visible: root.settings.hasLocations

            ListRow {
                objectName: "settingsBoardFor"
                text: qsTr("Board for")
                value: root.settings.boardLocationName.length > 0 ? root.settings.boardLocationName : qsTr("All locations")
                minimumHeight: Theme.size.rowHeightCompact
                showChevron: true
                onActivated: root.boardLocationRequested()
            }
        }

        Item {
            width: parent.width
            height: Theme.space.sectionGap
            visible: root.settings.hasLocations
        }

        // On the phone the board sits straight on the page. In a larger window it is in a card, as the iPad mock-ups draw it
        // (BoardSettings.ipad-*): the surface colour, 16 pt corners and 12 pt of padding.
        Rectangle {
            id: boardCard

            readonly property bool carded: !WindowLayout.compact
            readonly property real padding: carded ? Theme.space.sectionGap : 0

            objectName: "settingsBoardCard"
            width: parent.width
            height: board.height + 2 * padding
            radius: Theme.radius.card
            color: carded ? Theme.colour.surface : "transparent"

            MiniBoard {
                id: board

                objectName: "settingsBoard"

                x: boardCard.padding
                y: boardCard.padding
                width: boardCard.width - 2 * boardCard.padding
                model: root.settings.boardLayout
                onMoveRequested: (fromPosition, toPosition) => root.move(fromPosition, toPosition)
                onReplaceRequested: position => root.replaceRequested(position, board.tileItem(position - 1).typeId)
                onAddRequested: position => root.replaceRequested(position, "")
            }
        }

        // 10 pt under the resting board and 8 pt under the panel of a selected tile, as the two mock-ups have it.
        Item {
            width: parent.width
            height: board.selectedPosition > 0 ? Theme.space.tileGap : Theme.space.tileGap * 5 / 4
        }

        Text {
            textFormat: Text.PlainText
            objectName: "settingsBoardHint"
            x: Theme.space.tileGap / 2
            width: parent.width - 2 * x
            color: Theme.colour.textSecondary
            font: Theme.font.footnote.font
            lineHeightMode: Text.FixedHeight
            lineHeight: Theme.font.footnote.linePitch
            text: board.selectedPosition > 0 ? Words.forInput(qsTr("Tap a tile to select it. To move the tile, hold and drag it, or use the buttons. Each type keeps its colour.")) : Words.forInput(qsTr("Hold and drag a tile to move it. Tap a tile to change its error type. Tap + to add an error type. Each type keeps its colour."))
            wrapMode: Text.WordWrap
        }

        // 18 pt under the hint of the resting board and 8 pt under the hint of a selected tile.
        Item {
            width: parent.width
            height: board.selectedPosition > 0 ? Theme.space.tileGap : Theme.space.sectionGap * 3 / 2
        }

        GroupedList {
            objectName: "settingsOwnBoardGroup"
            width: parent.width
            visible: root.settings.boardLocationHasOwn
            footer: qsTr("This removes the %1 layout. The error types stay.").arg(root.settings.boardLocationName)

            ListRow {
                objectName: "settingsUseCommonBoard"
                text: qsTr("Use the board for all locations here")
                labelColour: Theme.colour.primaryText
                minimumHeight: Theme.size.rowHeightCompact
                onActivated: root.show(root.settings.removeLocationBoard())
            }
        }

        Item {
            width: parent.width
            height: Theme.space.sectionGap
            visible: root.settings.boardLocationHasOwn
        }

        // The optional second board (Stage 14, I-5; SecondBoardSettings): one switch. Off, the app is as it was; turning it off
        // again hides the board and the tab and deletes nothing.
        GroupedList {
            objectName: "settingsSecondBoardGroup"
            width: parent.width
            visible: root.boards !== null
            title: qsTr("Second board")
            footer: root.boards !== null && root.boards.interactionsEnabled ? qsTr("Set this to off to hide the board. The app does not delete the entries, the types or the people.") : qsTr("A second board for the work that you did. You can also include the people who helped. When this is off, the app does not show the board.")

            SettingsSwitchRow {
                objectName: "settingsSecondBoardRow"
                text: qsTr("Second board: Observations")
                description: qsTr("For the work that you did and the errors that occurred")
                checked: root.boards !== null && root.boards.interactionsEnabled
                onToggled: wanted => {
                    root.boards.interactionsEnabled = wanted;
                    // Turned on with nothing set up: go straight to the types (Stage 14, 4.1).
                    if (wanted && root.settings.interactionTypes.rowCount() === 0)
                        root.interactionTypesRequested();
                }
            }

            // The setup of the second board is here, under its switch, and only while the board is on. A type with no
            // [person] never opens the picker, so the People row is for those who want names.
            ListRow {
                objectName: "settingsInteractionTypes"
                visible: root.boards !== null && root.boards.interactionsEnabled
                text: qsTr("Observation types")
                minimumHeight: Theme.size.rowHeightCompact
                showChevron: true
                onActivated: root.interactionTypesRequested()
            }

            ListRow {
                objectName: "settingsPeople"
                visible: root.boards !== null && root.boards.interactionsEnabled
                text: qsTr("People")
                minimumHeight: Theme.size.rowHeightCompact
                showChevron: true
                onActivated: root.peopleRequested()
            }

            ListRow {
                objectName: "settingsNames"
                visible: root.boards !== null && root.boards.interactionsEnabled && root.exportPreferences !== null
                text: qsTr("Names in shared logs")
                value: root.nameLevelText(root.exportPreferences !== null ? root.exportPreferences.nameExport : "")
                minimumHeight: Theme.size.rowHeightCompact
                showChevron: true
                onActivated: root.namesRequested()
            }
        }

        Item {
            width: parent.width
            height: Theme.space.sectionGap
            visible: root.boards !== null
        }

        GroupedList {
            width: parent.width

            ListRow {
                objectName: "settingsErrorTypes"
                text: qsTr("Error types")
                minimumHeight: Theme.size.rowHeightCompact
                showChevron: true
                onActivated: root.errorTypesRequested()
            }

            ListRow {
                objectName: "settingsTemplates"
                text: qsTr("Note templates")
                minimumHeight: Theme.size.rowHeightCompact
                showChevron: true
                onActivated: root.templatesRequested()
            }

            ListRow {
                objectName: "settingsLocations"
                text: qsTr("Locations")
                minimumHeight: Theme.size.rowHeightCompact
                showChevron: true
                onActivated: root.locationsRequested()
            }

            ListRow {
                objectName: "settingsUnitEnvironments"
                text: qsTr("Number suffixes")
                value: root.settings.unitEnvironments.length
                minimumHeight: Theme.size.rowHeightCompact
                showChevron: true
                onActivated: root.unitEnvironmentsRequested()
            }

            ListRow {
                objectName: "settingsTester"
                text: qsTr("Tester")
                value: root.settings.tester
                minimumHeight: Theme.size.rowHeightCompact
                showChevron: true
                onActivated: root.testerRequested()
            }

            // The unit prefix and the totals line are on the list and nowhere else (Stage 7, F4): they are not behind the
            // tester, and no page repeats them.
            ListRow {
                objectName: "settingsUnitPrefixRow"
                text: qsTr("Unit prefix")
                value: root.settings.unitPrefix
                minimumHeight: Theme.size.rowHeightCompact
                showChevron: true
                onActivated: root.unitPrefixRequested()
            }

            SettingsSwitchRow {
                objectName: "settingsTotalsRow"
                text: qsTr("Include a totals line")
                checked: root.settings.includeTotals
                onToggled: wanted => root.show(root.settings.setIncludeTotals(wanted))
            }

            ListRow {
                objectName: "settingsTimeFormat"
                text: qsTr("Time format")
                value: root.timeFormatText(root.settings.timeStyle, root.settings.timeSeconds)
                minimumHeight: Theme.size.rowHeightCompact
                showChevron: true
                onActivated: root.timeFormatRequested()
            }

            ListRow {
                objectName: "settingsErrorPrefixRow"
                text: qsTr("Error prefix")
                value: root.settings.errorPrefix.length > 0 ? root.settings.errorPrefix : qsTr("None")
                minimumHeight: Theme.size.rowHeightCompact
                showChevron: true
                onActivated: root.errorPrefixRequested()
            }

            ListRow {
                objectName: "settingsImportExport"
                text: qsTr("Import or export setup")
                minimumHeight: Theme.size.rowHeightCompact
                showChevron: true
                onActivated: root.importExportRequested()
            }
        }

        Item {
            width: parent.width
            height: Theme.space.sectionGap
        }

        // The help: the topics in the app, which work without a connection, and the pages of the site (Stage 10, 10.6).
        GroupedList {
            objectName: "settingsHelpGroup"
            width: parent.width
            title: qsTr("Help")
            footer: qsTr("You can read the quick help without a connection. The guide, support and privacy pages open in your browser.")

            ListRow {
                objectName: "settingsQuickHelp"
                text: qsTr("Quick help")
                minimumHeight: Theme.size.rowHeightCompact
                showChevron: true
                onActivated: root.quickHelpRequested()
            }

            ListRow {
                objectName: "settingsUserGuide"
                text: qsTr("User guide")
                minimumHeight: Theme.size.rowHeightCompact
                showExternal: true
                accessibleName: qsTr("User guide, opens in your browser")
                onActivated: root.guideRequested(HelpTopics.guideAddress)
            }

            ListRow {
                objectName: "settingsSupport"
                text: qsTr("Support")
                minimumHeight: Theme.size.rowHeightCompact
                showExternal: true
                accessibleName: qsTr("Support, opens in your browser")
                onActivated: root.guideRequested(HelpTopics.supportAddress)
            }

            ListRow {
                objectName: "settingsPrivacy"
                text: qsTr("Privacy")
                minimumHeight: Theme.size.rowHeightCompact
                showExternal: true
                accessibleName: qsTr("Privacy, opens in your browser")
                onActivated: root.guideRequested(HelpTopics.privacyAddress)
            }
        }

        Item {
            width: parent.width
            height: Theme.space.sectionGap
            visible: root.aboutAvailable
        }

        GroupedList {
            width: parent.width
            visible: root.aboutAvailable

            ListRow {
                objectName: "settingsAboutRow"
                text: qsTr("About Field Test")
                minimumHeight: Theme.size.rowHeightCompact
                showChevron: true
                onActivated: root.aboutRequested()
            }
        }
    }
}

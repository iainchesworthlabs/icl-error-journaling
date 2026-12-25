// SPDX-License-Identifier: GPL-3.0-or-later
pragma ComponentBehavior: Bound
import QtQuick
import ErrorJournalingApp

// The Settings screen (Stage 4, package 4.12; PRF-01 to 07, 10): the miniature board on which the tester arranges the
// tiles, and the list of the rest of the setup. It is the root of the Settings tab, placed by the shell above the tab bar,
// and it takes the one model it shows:
//
//   settings   the SettingsModel (properties and invokables as in the Stage 3 plan; `boardLayout` is the model of the
//              miniature board)
//
// What it does itself:
//   the board        a hold and drag, or Move earlier and Move later, calls `settings.moveBoardTile(from, to)`; Change
//                    error type, and a tap on an empty tile, open a sheet of the error types and a choice calls
//                    `settings.assignBoardTile(position, typeId)`. Its "New error type…" opens the name sheet, whose Save
//                    calls `settings.addErrorTypeAt(name, position)`: the type is made and put on the tile in one change.
//                    Positions are 1 to 11 and Other is 12. The page does not scroll while a tile is being dragged.
//   the board for    the row above the board opens a sheet that selects whose board it is: the one of all locations, or
//                    the one of a location (`settings.boardLocation`). The screen starts on the board that the Log screen
//                    shows, which is the one of `currentLocationId` when that location has its own.
//   the pages        the tester, the time format, the import and export page and the About pages (the build, the
//                    licence, the open-source components and each licence text) are pushed on the screen's own
//                    stack, with a Back in the title bar. The tester page also holds "In the shared log": the row
//                    of the unit prefix, which opens a page of its own, and the totals switch. The Settings mock-up has
//                    no row for either, so they are there and not on the list.
//   the refusals     while a save is in flight the model refuses another change, and says so in words; a refusal, and a
//                    write that failed, show inline. While `settings.loading` the page shows its skeleton.
//
// What it leaves to the shell, as signals (the editors are package 4.13, the file dialog is the platform's):
//
//   errorTypesRequested, templatesRequested, locationsRequested, unitEnvironmentsRequested   open the editor of that list
//   importRequested, exportRequested                              choose a file, then `settings.loadImport(path)` or
//                                                                 `settings.exportTo(path)`
//   openUrlRequested                                               open an address (the source code, a page of the guide) in the browser
//   helpRequested                                                  show the help sheet of a topic (Stage 10, 10.6)
//
// The shell may show an editor on the screen's stack with `pushPage` (the Back of the title bar then returns to the list),
// and goes back to the list with `popToRoot` when the Settings tab is tapped again. The shell
// sets `sheetLayer` to the layer of its own SheetHost, so that the two sheets of this screen cover the tab bar as well;
// without it they stay in the screen's own SheetHost, which ends above the tab bar.
Item {
    id: root

    required property var settings
    // Which boards there are (BoardState): `interactionsEnabled`, and the way to turn it on. Null leaves the Second board group
    // out, which is the app of v1.
    property var boards: null
    // How shared text is written (ExportPreferences): `nameExport`. Null leaves the Names row out.
    property var exportPreferences: null
    // The About pages (PRF-12): the AboutModel, and the bridge's timing line that five taps on the changelog's first heading show. Without a
    // model there is no About row.
    property var about: null
    property string timingText
    // The location in Today's details (`session.locationId`), or "" for none or one that was typed.
    property string currentLocationId: ""
    // The layer of the window's SheetHost, when the shell has one; null keeps the sheets in the screen's own.
    property Item sheetLayer: null
    // The Developer page behind About (docs/profiling.md): the DeveloperModel. Without it About has no Developer row.
    property var developer: null
    // Whether the timing line is shown on the changelog page, and with it the Developer row of the About page.
    property bool timingShown: false
    // Which versions this app has (WhatsNewState), for the changelog behind the Version row of the About page. Null: no changelog.
    property var whatsNew: null

    signal errorTypesRequested
    // The interaction types editor and the People screen (Stage 14, 4.5): the second board's setup.
    signal interactionTypesRequested
    signal peopleRequested
    signal templatesRequested
    signal locationsRequested
    signal unitEnvironmentsRequested
    signal importRequested
    signal exportRequested
    // An address, such as the source code, is to be opened in the browser (the About page).
    signal openUrlRequested(string url)
    // A help button, or a row of Quick help, asks for the sheet of a topic (HelpTopics): its id.
    signal helpRequested(string topic)

    // The safe-area insets, for a test: the platform's are used unless `overrideInsets` is set.
    property alias overrideInsets: frame.overrideInsets
    property alias overrideTop: frame.overrideTop
    property alias overrideBottom: frame.overrideBottom
    property alias overrideLeft: frame.overrideLeft
    property alias overrideRight: frame.overrideRight
    readonly property real topInset: frame.topInset
    // How many pages are on the stack: 1 is the list.
    readonly property int depth: stack.depth

    // Shows a page of the shell's on the stack of this screen. `component` is a Component whose root fills the stack.
    function pushPage(component: Component, properties: var): void {
        stack.push(component, properties);
    }

    // The About page, over the list.
    function showAbout(): void {
        popToRoot();
        if (about !== null)
            stack.push(aboutPage);
    }

    function popPage(): void {
        stack.pop();
    }

    function popToRoot(): void {
        stack.pop(null);
    }

    // The choice of a type for the empty tile at `position` (1 to 11): the shell's way in from an empty tile of the Log
    // screen.
    function addTypeAt(position: int): void {
        showCurrentBoard();
        picker.openFor(position, "");
    }

    // Shows the board that the Log screen shows now.
    function showCurrentBoard(): void {
        settings.boardLocation = settings.locationHasBoard(currentLocationId) ? currentLocationId : "";
    }

    // Puts the sheets in the shell's layer, the picker first, so that the name sheet is over it.
    function placeSheets(): void {
        if (sheetLayer === null)
            return;
        picker.parent = sheetLayer;
        newType.parent = sheetLayer;
        boardFor.parent = sheetLayer;
    }

    onSheetLayerChanged: placeSheets()
    onCurrentLocationIdChanged: showCurrentBoard()
    Component.onCompleted: {
        placeSheets();
        showCurrentBoard();
    }

    // The locations are known when the setup has been read.
    Connections {
        target: root.settings

        property bool waiting: root.settings.loading

        function onConfigurationChanged(): void {
            if (waiting && !root.settings.loading) {
                waiting = false;
                root.showCurrentBoard();
            }
        }
    }

    SafeFrame {
        id: frame

        anchors.fill: parent
    }

    SheetHost {
        anchors.fill: parent

        PageStack {
            id: stack

            anchors.fill: parent
            accessibleName: qsTr("Settings pages")
            initialItem: listPage
        }

        sheets: [
            SettingsTypePicker {
                id: picker

                objectName: "settingsTypePicker"
                settings: root.settings
                overrideInsets: root.overrideInsets
                overrideTop: root.overrideTop
                overrideBottom: root.overrideBottom
                overrideLeft: root.overrideLeft
                overrideRight: root.overrideRight
                onNewTypeRequested: position => newType.openForPosition(position)
            },
            SettingsBoardForSheet {
                id: boardFor

                objectName: "settingsBoardForSheet"
                settings: root.settings
                currentLocationId: root.currentLocationId
                overrideInsets: root.overrideInsets
                overrideTop: root.overrideTop
                overrideBottom: root.overrideBottom
                overrideLeft: root.overrideLeft
                overrideRight: root.overrideRight
            },
            ErrorTypeEdit {
                id: newType

                objectName: "settingsNewType"
                settings: root.settings
                overrideInsets: root.overrideInsets
                overrideTop: root.overrideTop
                overrideBottom: root.overrideBottom
                overrideLeft: root.overrideLeft
                overrideRight: root.overrideRight
            }
        ]
    }

    Component {
        id: listPage

        SettingsList {
            settings: root.settings
            boards: root.boards
            exportPreferences: root.exportPreferences
            aboutAvailable: root.about !== null
            topInset: frame.topInset
            onErrorTypesRequested: root.errorTypesRequested()
            onInteractionTypesRequested: root.interactionTypesRequested()
            onPeopleRequested: root.peopleRequested()
            onTemplatesRequested: root.templatesRequested()
            onLocationsRequested: root.locationsRequested()
            onUnitEnvironmentsRequested: root.unitEnvironmentsRequested()
            onTesterRequested: stack.push(textPage, {
                "kind": "tester"
            })
            onUnitPrefixRequested: stack.push(textPage, {
                "kind": "unitPrefix",
                "backText": qsTr("Settings")
            })
            onErrorPrefixRequested: stack.push(errorPrefixPage)
            onTimeFormatRequested: stack.push(timeFormatPage)
            onNamesRequested: stack.push(namesPage)
            onBoardLocationRequested: boardFor.open()
            onImportExportRequested: stack.push(importExportPage)
            onQuickHelpRequested: stack.push(quickHelpPage)
            onHelpTopicRequested: topic => root.helpRequested(topic)
            onGuideRequested: url => root.openUrlRequested(url)
            onAboutRequested: stack.push(aboutPage)
            onReplaceRequested: (position, typeId) => picker.openFor(position, typeId)
        }
    }

    Component {
        id: errorPrefixPage

        SettingsErrorPrefixPage {
            settings: root.settings
            topInset: frame.topInset
            onCloseRequested: stack.pop()
        }
    }

    Component {
        id: textPage

        SettingsTextPage {
            settings: root.settings
            topInset: frame.topInset
            onCloseRequested: stack.pop()
        }
    }

    Component {
        id: timeFormatPage

        SettingsTimeFormatPage {
            settings: root.settings
            topInset: frame.topInset
            onCloseRequested: stack.pop()
        }
    }

    Component {
        id: namesPage

        SettingsNamesPage {
            exportPreferences: root.exportPreferences
            topInset: frame.topInset
            onCloseRequested: stack.pop()
        }
    }

    Component {
        id: importExportPage

        SettingsImportExportPage {
            settings: root.settings
            topInset: frame.topInset
            onCloseRequested: stack.pop()
            onImportRequested: root.importRequested()
            onExportRequested: root.exportRequested()
            onHelpRequested: root.helpRequested("setupFile")
        }
    }

    Component {
        id: quickHelpPage

        SettingsQuickHelpPage {
            topInset: frame.topInset
            onCloseRequested: stack.pop()
            onTopicRequested: topic => root.helpRequested(topic)
        }
    }

    Component {
        id: aboutPage

        SettingsAboutPage {
            about: root.about
            developer: root.developer
            developerShown: root.timingShown
            onDeveloperRequested: stack.push(developerPage)
            changelogAvailable: root.whatsNew !== null
            onChangelogRequested: stack.push(changelogPage)
            topInset: frame.topInset
            onCloseRequested: stack.pop()
            onOpenUrlRequested: url => root.openUrlRequested(url)
            onLicenceRequested: licenceId => stack.push(licencePage, {
                    "licenceId": licenceId
                })
        }
    }

    Component {
        id: developerPage

        SettingsDeveloperPage {
            developer: root.developer
            topInset: frame.topInset
            onCloseRequested: stack.pop()
        }
    }

    Component {
        id: changelogPage

        SettingsChangelogPage {
            whatsNew: root.whatsNew
            timingText: root.timingText
            timingShown: root.timingShown
            topInset: frame.topInset
            onCloseRequested: stack.pop()
            onTimingToggled: root.timingShown = !root.timingShown
        }
    }

    Component {
        id: licencePage

        SettingsLicencePage {
            about: root.about
            topInset: frame.topInset
            onCloseRequested: stack.pop()
        }
    }
}

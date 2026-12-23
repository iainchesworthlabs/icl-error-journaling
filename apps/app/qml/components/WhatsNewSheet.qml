// SPDX-License-Identifier: GPL-3.0-or-later
pragma ComponentBehavior: Bound
import QtQuick
import ErrorJournalingApp

// The What's New sheet: the changes of WhatsNewNotes, a heading for each version and a line for each change. The shell opens
// it once after an update with the versions that are new to the person (`showNew`), and the What's new row of the About page
// opens it with every version (`showAll`).
//
//     WhatsNewSheet { id: whatsNew; seen: whatsNewState }
//
// Like the help sheet, it is as tall as its text and scrolls when the text is taller than the window allows. A screen reader
// reads the version as a heading and each change as a line of its own; the bullets are drawn and not read.
Sheet {
    id: root

    // Which versions the app has and which the person has seen (WhatsNewState): `includes`, `isNew`, `markSeen`.
    // Null shows nothing.
    property var seen: null
    // The versions and their changes, newest first. The app's own unless a test gives others.
    property var releases: WhatsNewNotes.releases
    // The versions on the sheet.
    property var shownReleases: []
    // Whether there is anything to show from the About page.
    readonly property bool hasNotes: root.seen !== null && root.releases.some(release => root.seen.includes(release.version))

    // Shows the versions that are new to the person and counts them as seen. With none, it does not open.
    function showNew(): void {
        if (root.seen === null)
            return;
        root.present(root.releases.filter(release => root.seen.isNew(release.version)));
        root.seen.markSeen();
    }

    // Shows every version up to the one of this app.
    function showAll(): void {
        if (root.seen !== null)
            root.present(root.releases.filter(release => root.seen.includes(release.version)));
    }

    function present(wanted: var): void {
        if (wanted.length === 0)
            return;
        root.shownReleases = wanted;
        flick.contentY = 0;
        root.open();
    }

    accessibleName: qsTr("What’s new")
    detent: Sheet.Content
    contentImplicitHeight: Math.min(bar.height + flick.contentHeight, root.available - root.grabberZone - root.bottomInset)

    Item {
        anchors.fill: parent

        NavBar {
            id: bar

            objectName: "whatsNewBar"
            width: parent.width
            inSheet: true
            title: qsTr("What’s new")
            trailingText: qsTr("Done")
            onTrailingTriggered: root.close()
        }

        Flickable {
            id: flick

            objectName: "whatsNewFlickable"
            y: bar.height
            width: parent.width
            height: parent.height - y
            contentWidth: width
            contentHeight: notes.height + 2 * Theme.space.sectionGap
            boundsBehavior: Flickable.StopAtBounds
            clip: true

            Column {
                id: notes

                objectName: "whatsNewNotes"
                x: Theme.space.screenMargin + Theme.space.tileGap / 2
                width: flick.width - 2 * x
                spacing: 2 * Theme.space.sectionGap

                Repeater {
                    model: root.shownReleases

                    delegate: Column {
                        id: release

                        required property var modelData

                        objectName: "whatsNewRelease"
                        width: notes.width
                        spacing: Theme.space.sectionGap

                        Text {
                            objectName: "whatsNewVersion"
                            width: parent.width
                            wrapMode: Text.WordWrap
                            textFormat: Text.PlainText
                            color: Theme.colour.textSecondary
                            font: Theme.font.bannerTitle.font
                            text: qsTr("Version %1").arg(release.modelData.version)
                            Accessible.role: Accessible.Heading
                            Accessible.name: text
                        }

                        Repeater {
                            model: release.modelData.changes

                            delegate: Item {
                                id: change

                                required property string modelData

                                width: release.width
                                height: changeText.height

                                Text {
                                    id: bullet

                                    textFormat: Text.PlainText
                                    color: Theme.colour.primaryText
                                    font: Theme.font.body.font
                                    text: "•"
                                    Accessible.ignored: true
                                }

                                Text {
                                    id: changeText

                                    objectName: "whatsNewChange"
                                    x: bullet.width + Theme.space.tileGap
                                    width: parent.width - x
                                    wrapMode: Text.WordWrap
                                    textFormat: Text.PlainText
                                    color: Theme.colour.textPrimary
                                    font: Theme.font.body.font
                                    text: change.modelData
                                    Accessible.role: Accessible.StaticText
                                    Accessible.name: text
                                }
                            }
                        }
                    }
                }
            }
        }
    }
}

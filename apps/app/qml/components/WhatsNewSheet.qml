// SPDX-License-Identifier: GPL-3.0-or-later
pragma ComponentBehavior: Bound
import QtQuick
import ErrorJournalingApp

// The What's New sheet: the changes of WhatsNewNotes that are new to the person, a heading for each version and a line for
// each change. The shell opens it once after an update (`showNew`). Every version is on the changelog page, behind the
// Version row of the About page.
//
//     WhatsNewSheet { id: whatsNew; seen: whatsNewState }
//
// Like the help sheet, it is as tall as its text and scrolls when the text is taller than the window allows.
Sheet {
    id: root

    // Which versions the person has seen (WhatsNewState): `isNew`, `markSeen`.
    // Null shows nothing.
    property var seen: null
    // The versions and their changes, newest first. The app's own unless a test gives others.
    property var releases: WhatsNewNotes.releases
    // The versions on the sheet.
    property var shownReleases: []

    // Shows the versions that are new to the person and counts them as seen. With none, it does not open.
    function showNew(): void {
        if (root.seen === null)
            return;
        root.present(root.releases.filter(release => root.seen.isNew(release.version)));
        root.seen.markSeen();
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

            ReleaseNotesList {
                id: notes

                x: Theme.space.screenMargin + Theme.space.tileGap / 2
                width: flick.width - 2 * x
                releases: root.shownReleases
            }
        }
    }
}

// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import ErrorJournalingApp

// The changelog: what is new in this version and in each one before it, newest first. It is pushed from the Version row of the
// About page. The notes are those of WhatsNewNotes, which the What's New sheet shows after an update.
//
// Five quick taps on the heading of the first version show or hide the timing line the exit gate is read from on a phone (Stage 5,
// "Timing marks"): `launch 812 ms; tap 41 ms (last of 12), median 38 ms, worst 77 ms`. There is no Mac to read the marks with, so
// this line is how the numbers get off a TestFlight build. The heading is read as a heading, not as a control, and says nothing of
// the gesture. The screen keeps whether the line is shown (`timingShown`).
//
// This file is a part of SettingsScreen and is tested through it.
SettingsPage {
    id: root

    // Which versions this app has (WhatsNewState): the notes of a version that is not out yet are left out.
    required property var whatsNew
    // The timing line from the bridge, and whether it is shown.
    property string timingText: ""
    property bool timingShown: false

    // The taps that show or hide the line, counted by the pointer handler.
    readonly property int tapsToToggle: 5

    // The page was left.
    signal closeRequested
    // The timing line is to be shown or hidden.
    signal timingToggled

    title: qsTr("Changelog")
    leadingText: qsTr("About")
    bodySpacing: Theme.space.sectionGap
    onLeadingTriggered: closeRequested()

    Text {
        objectName: "settingsTiming"
        width: parent.width
        visible: root.timingShown && root.timingText.length > 0
        horizontalAlignment: Text.AlignHCenter
        wrapMode: Text.WordWrap
        textFormat: Text.PlainText
        color: Theme.colour.textSecondary
        font: Theme.font.caption.font
        text: root.timingText
    }

    ReleaseNotesList {
        objectName: "changelogNotes"
        x: Theme.space.tileGap / 2
        width: parent.width - 2 * x
        countTaps: true
        releases: WhatsNewNotes.releases.filter(release => root.whatsNew.includes(release.version))
        onFirstVersionTapped: count => {
            if (count % root.tapsToToggle === 0)
                root.timingToggled();
        }
    }
}

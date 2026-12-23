// SPDX-License-Identifier: GPL-3.0-or-later
pragma Singleton
import QtQuick

// What changed in each version, for the What's New sheet. The text is held here and nowhere else in the app.
//
// The newest version is first. A line is one change that a person can see, in plain text with no markup: new features
// first, then changes, then fixes. The App Store takes the same text: when the project has the version of the first entry,
// store/appstore/en-AU/release_notes.txt must hold its lines, each after "- " (whats_new_notes_test.cpp). A new minor
// version needs an entry of its own before its version number is set; the same test fails until it has one.
QtObject {
    readonly property var releases: [
        {
            "version": "1.1.0",
            "changes": [qsTr("After an update, the app shows you what is new. To read it again, go to Settings, About Field Test, What’s new."), qsTr("A shared log no longer writes “(Free Text)” or “(Observation)” after the time.")]
        }
    ]
}

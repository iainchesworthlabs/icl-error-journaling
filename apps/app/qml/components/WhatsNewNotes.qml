// SPDX-License-Identifier: GPL-3.0-or-later
pragma Singleton
import QtQuick

// What changed in each version, for the What's New sheet and the changelog page. The text is held here and nowhere else in the app.
//
// The newest version is first. A line is one change that a person can see, in plain text with no markup: new features
// first, then changes, then fixes. The App Store takes the same text: when the project has the version of the first entry,
// store/appstore/en-AU/release_notes.txt must hold its lines, each after "- " (whats_new_notes_test.cpp). A new minor
// version needs an entry of its own before its version number is set; the same test fails until it has one.
QtObject {
    readonly property var releases: [
        {
            "version": "1.3.0",
            "changes": [qsTr("When you install the app, the second board, Observations, is now on. Use it to log the work that you did, for example “Paired with [person]”."), qsTr("An update does not change your boards. To show or hide Observations, go to Settings, Second board."), qsTr("Screen readers, for example VoiceOver, now read the tiles, the log and the other controls."), qsTr("On a computer or on an iPad with a keyboard, use the Tab key, the arrow keys, Return and shortcuts."), qsTr("On a computer, the app does not miss a setup file that you open while the app is open.")]
        },
        {
            "version": "1.2.0",
            "changes": [qsTr("Field Test is now an app for computers too."), qsTr("On a computer, double-click a tile to log an error, and right-click an entry to edit, copy or delete it."), qsTr("On a computer or on an iPad with a keyboard, use the Tab key, the arrow keys, Return and shortcuts."), qsTr("On a computer, double-click a setup file to open it in the app."), qsTr("On a computer, share a log from Review, or a past log from History.")]
        },
        {
            "version": "1.1.0",
            "changes": [qsTr("In History, count the errors of each type for the last 7 days, the last 30 days or all days."), qsTr("In History, share the entries of several days as a CSV file, which opens in a spreadsheet."), qsTr("On iPhone and iPad, log an error from the Shortcuts app, the Action Button or a Lock Screen widget."), qsTr("An error type can ask for up to two details after you log it, for example “Expected” and “Actual”."), qsTr("An error type can have its own phrase for the log, with the unit in it."), qsTr("A location can have its own board of error types."), qsTr("With totals on, the log can also count the observations of each type."), qsTr("After an update, the app shows you what is new. To read it again, go to Settings, About Field Test, and tap Version."), qsTr("The messages and help in the app are shorter and clearer."), qsTr("The app always shows names and notes as plain text, and does not load a picture from an address in them."), qsTr("If the microphone is not available, for example during a call, the app tells you. Before, the app could close."), qsTr("The app tries again to keep a note that it could not save while you typed it."), qsTr("A shared log no longer writes “(Free Text)” or “(Observation)” after the time.")]
        },
        {
            "version": "1.0.0",
            "changes": [qsTr("Double-tap a tile to log an error with the time."), qsTr("Note templates for what you write every day."), qsTr("The day’s log, with a header."), qsTr("Filter the log by kind or by words, without changing what you share."), qsTr("Share the day’s log as plain text."), qsTr("Every earlier day kept on your device."), qsTr("Set up the board your way, by hand or from a setup file."), qsTr("Light and dark appearance, and larger text."), qsTr("On iPad, the board and the log side by side."), qsTr("An optional second board, Observations.")]
        }
    ]
}

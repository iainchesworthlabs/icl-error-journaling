// SPDX-License-Identifier: GPL-3.0-or-later
pragma Singleton
import QtQuick

// The words for a computer. The texts of the app are written for a finger on a phone, "Double-tap a tile", and there is one
// text for every system. On a computer `forInput` says the same for a mouse: "Double-click a tile".
//
//     text: Words.forInput(qsTr("Tap a tile to select it."))
//
// It takes a text of the app and nothing that a person typed: give it the text before `arg` puts a name in it, because an error
// type can be called "Tap not heard". A text in another language has none of these words and is returned as it is.
QtObject {
    id: root

    // The app runs on a computer. The shell sets it from the window.
    property bool computer: false

    // Each phrase and what a computer says for it, in the order in which they are looked for.
    readonly property var phrases: [[/\bSwipe an entry left to show\b/g, "Right-click an entry to show"], [/\bSwipe left to show\b/g, "Right-click it to show"], [/\bSwipe here\b/g, "Drag here"], [/\baccidental touch\b/g, "accidental click"], [/\bDouble-tap\b/g, "Double-click"], [/\bdouble-tap\b/g, "double-click"], [/\bTap\b/g, "Click"], [/\btap\b/g, "click"], [/\b(this|the|different) phone\b/g, "$1 computer"]]

    function forInput(text: string): string {
        if (!computer)
            return text;
        let result = text;
        for (const phrase of phrases)
            result = result.replace(phrase[0], phrase[1]);
        return result;
    }
}

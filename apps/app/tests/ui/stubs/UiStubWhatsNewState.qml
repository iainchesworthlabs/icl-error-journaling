// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick

// Which version's What's New was seen (WhatsNewState), for the tests of the sheet and the shell. It has the names of the real
// one. The app is newer than every version of the notes, so that a test does not depend on the project's version; `fresh` is
// whether the notes are new to the person.
QtObject {
    id: root

    property bool fresh: true
    property int seenCalls: 0

    function includes(version: string): bool {
        return version.length > 0;
    }

    function isNew(version: string): bool {
        return root.fresh && version.length > 0;
    }

    function markSeen(): void {
        root.seenCalls += 1;
        root.fresh = false;
    }
}

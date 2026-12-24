// SPDX-License-Identifier: GPL-3.0-or-later
pragma Singleton
import QtQuick

// The in-app help: the topics that the help buttons, the
// Quick help list in Settings and the HelpSheet show, and the addresses of the online guide that go with them.
//
// The help is text in the app and works without a connection. A topic is a short heading and two to five paragraphs, and
// each names the section of the guide that says more (`page` and `anchor`, relative to the site). The text is the same
// wherever it is shown because it is held here and nowhere else. `tools/ci/check_help_links.py` holds every `page` and
// `anchor` to a heading of the guide, and `siteUrl` is held to `site_url` in `mkdocs.yml` by
// `tools/ci/check_site_address.py`.
//
// A paragraph may use <b> for the words of a button, as the guide does. The words are the app's own.
QtObject {
    id: root

    // Where the documentation site is. It is the one address in the app: change `site_url` in `mkdocs.yml` and this line
    // together (docs/ci.md, "The site address"); a check fails until they agree. Nothing else in the app names the host.
    readonly property string siteUrl: "https://iainchesworthlabs.com/field-test/"

    // The pages the Help group of Settings opens, as paths under the site.
    readonly property string guidePath: "guide/"
    readonly property string supportPath: "support/"
    readonly property string privacyPath: "privacy/"
    // The page that explains every message of a refused setup file, for the row of the import errors screen.
    readonly property string setupFileFixPage: "guide/setup-file/"
    readonly property string setupFileFixAnchor: "when-the-app-refuses-a-file"

    // The topics, in the order of the Quick help list. `id` is what a help button asks for.
    readonly property var topics: [
        {
            "id": "logging",
            "title": qsTr("Logging an error"),
            "paragraphs": [qsTr("<b>Double-tap</b> a tile to log that error. One tap does not log an error. It only shows a hint. Thus, an accidental touch does not make an entry."), qsTr("A message with <b>Undo</b> shows for five seconds. If you double-tap the same tile during this time, the count increases: ×2, ×3."), qsTr("<b>Hold</b> a tile to log the error with a note. If you typed a note first, the app adds it to the entry. If not, the entry opens and you can type a note."), qsTr("Tap <b>Other…</b> to see all the error types and a search field. To change or delete an entry, use the Review tab.")],
            "page": "guide/logging/",
            "anchor": "log-an-error-double-tap"
        },
        {
            "id": "board",
            "title": qsTr("Setting up the board"),
            "paragraphs": [qsTr("Your board has 11 tiles and the <b>Other…</b> tile. You cannot move the <b>Other…</b> tile."), qsTr("<b>Hold and drag</b> a tile to move it."), qsTr("<b>Tap</b> a tile to change its error type. If the type is on the board, the two tiles interchange positions."), qsTr("Tap <b>+</b> in an empty position to add a type. To make a type, select <b>New error type…</b>."), qsTr("Types that are not on the board are in <b>Other…</b> on the Log screen.")],
            "page": "guide/setup/",
            "anchor": "your-board"
        },
        {
            "id": "errorTypes",
            "title": qsTr("Error types"),
            "paragraphs": [qsTr("<b>Error types</b> shows all the errors that you can log. Tap <b>Add an error type</b> to make a new one."), qsTr("The first 11 types in the list are on the board, in the same sequence. The other types are in <b>Other…</b> on the Log screen."), qsTr("To change the sequence, drag the handle or use the arrows. Tap a type to change its name or its colour."), qsTr("When you retire a type, the app removes it from the board and from Other. The type stays on the entries that you logged before.")],
            "page": "guide/setup/",
            "anchor": "error-types"
        },
        {
            "id": "templates",
            "title": qsTr("Note templates"),
            "paragraphs": [qsTr("A template is a note that you log frequently. Its chip is above the note field on the Log screen."), qsTr("<b>Name</b> is the text on the chip. <b>Question to ask</b> is the question that the app shows when you tap the chip, for example “Which task?”."), qsTr("<b>Line in the log</b> is the text that the app writes. Tap <b>Insert answer</b> to put the answer in the line, for example “Began task [answer]”."), qsTr("The <b>Example</b> at the bottom shows how the line will look.")],
            "page": "guide/setup/",
            "anchor": "note-templates"
        },
        {
            "id": "details",
            "title": qsTr("Today’s details"),
            "paragraphs": [qsTr("The card at the top of the Log screen shows the header of the log. The header has the unit, the location, the software version, the date and your name. You can log an error when some fields are empty."), qsTr("<b>Unit number:</b> type only the number. The app adds the unit prefix from Settings."), qsTr("<b>Software version:</b> type only numbers and dots, for example 1.4.2. <b>Commit</b> is the short code that identifies the build. If you do not know the commit, keep this field empty."), qsTr("If the version changes during the day, change it here. Then select <b>It changed during the day</b>. The entries before the change keep the previous version.")],
            "page": "guide/todays-details/",
            "anchor": ""
        },
        {
            "id": "setupFile",
            "title": qsTr("Import or export a setup file"),
            "paragraphs": [qsTr("A setup file contains your board, locations, note templates and preferences. It does not contain logs."), qsTr("<b>Export this setup…</b> makes a file that you can send to a different phone or person. <b>Import a setup file…</b> reads a file."), qsTr("When you import a file, it <b>replaces</b> your setup. You cannot undo this. To keep your setup, export it first. Your logs do not change."), qsTr("If a file has errors, the app shows all of them in the sequence of the file. The app does not change your setup.")],
            "page": "guide/setup/",
            "anchor": "importing-and-exporting-a-setup-file"
        },
        {
            "id": "review",
            "title": qsTr("Review and sharing"),
            "paragraphs": [qsTr("<b>Review</b> shows today’s log with the same words that you share. Tap the magnifier to open <b>Filter</b> and show only some entries. Share log and Copy log always use the full log."), qsTr("Tap an entry to edit it. Swipe an entry left to show <b>Copy</b> and <b>Delete</b>."), qsTr("<b>Share log</b> opens the share sheet with the log as plain text. Only Share log identifies the log as shared. <b>Copy log</b> does not."), qsTr("A past log is in History. You can share it again from there."), qsTr("An observation is on a different line, without <b>T|</b>. A shared log shows a person’s initials. In Settings, you can select the full name or <b>someone</b> as an alternative. Review always shows the full name.")],
            "page": "guide/sharing/",
            "anchor": "review"
        },
        {
            "id": "interactionTypes",
            "title": qsTr("Observation types"),
            "paragraphs": [qsTr("<b>Observation types</b> are the tiles of the optional Observations board. Use them for the work that you did near the unit. Tap <b>Add an observation type</b> to make one."), qsTr("<b>Line in the log</b> is the text that the app writes. Tap <b>Insert person</b> to put <b>[person]</b> in the line, for example “Paired with [person]”. After you log a type with <b>[person]</b>, select the person."), qsTr("Tap <b>Insert answer</b> to put <b>[answer]</b> in the line. After you log the type, type the answer. If the line is empty, the log shows the name of the type. For example, “Paired with [person]” becomes “Paired with Alex Sample” when you select that person."), qsTr("The first 11 types are on the board, in the same sequence. The other types are in <b>Other…</b>. A retired type stays on the entries that you logged before.")],
            "page": "guide/setup/",
            "anchor": "the-second-board-observations-optional"
        },
        {
            "id": "people",
            "title": qsTr("People"),
            "paragraphs": [qsTr("<b>People</b> contains the names for an observation such as “Paired with [person]”. These names are optional. If a tile does not have <b>[person]</b> in its line, the app does not show the list of names."), qsTr("Type a name in <b>New person</b> and tap <b>Add person</b>. If the person is always at one location, select that location. <b>Everyone</b> selects all the people at the current location."), qsTr("Tap a name to change it or its location. Past entries show the new name. <b>Retire</b> removes the name from the picker, but the name stays on past entries. <b>Forget</b> permanently removes the name from this device, and the entries show “someone”."), qsTr("Names stay on this device. In <b>Names in shared logs</b>, select how a shared log shows them: as initials, in full or as “someone”.")],
            "page": "guide/setup/",
            "anchor": "people"
        }
    ]

    readonly property string guideAddress: siteUrl + guidePath
    readonly property string supportAddress: siteUrl + supportPath
    readonly property string privacyAddress: siteUrl + privacyPath
    readonly property string setupFileFixAddress: siteUrl + setupFileFixPage + "#" + setupFileFixAnchor

    // The topic with this id, or null.
    function topic(id: string): var {
        for (let i = 0; i < topics.length; ++i) {
            if (topics[i].id === id)
                return topics[i];
        }
        return null;
    }

    // The section of the guide that says more about a topic: the site, the page and, when there is one, the heading.
    function topicAddress(id: string): string {
        const found = topic(id);
        if (!found)
            return siteUrl;
        return siteUrl + found.page + (found.anchor.length > 0 ? "#" + found.anchor : "");
    }
}

# Field Test – design package v1

The tester approved the eight light-mode screens (1 to 8 below) on 7 Nov 2026. They are the visual reference for the app's screens. Package 4.2 of Stage 4 added the screens that package lacked (9 to 34) and the dark palette; the owner reviewed every light and dark screen on 7 Nov 2026 and accepted them; Stage 4 builds them on the owner's approval (owner, 7 Nov 2026), and the tester approves them on a TestFlight build, with any change she asks for going into a later build (see [Review of the 4.2 drafts](#review-of-the-42-drafts)). All names, sites and error types shown are fictional placeholders; the real values come only from the configuration file at runtime.

## What is here

| Path | Contents |
| --- | --- |
| `tokens.json` | Colours (light and dark), tile palette (light and dark), type scale, spacing, radii, sizes and motion values taken from the screens. |
| `contrast.md` | The hand-checked contrast ratios of every dark text and non-text pair, and the hue check of the dark tiles. |
| App icon | Not a file here: `tools/store/make_app_icon.py` draws it (see [The app icon](#the-app-icon)). |
| `screens/Name.dc.html` | Mock-up source for each screen in light mode: plain HTML with inline styles at iPhone 17 size (402 × 874 pt). |
| `screens/Name.dark.dc.html` | The same screen in dark mode. Every screen below has both files. |
| `screens/Name.ipad-portrait.dc.html`, `screens/Name.ipad-landscape.dc.html` | The iPad layouts of Stage 8, with a `.dark` version of each (see [iPad screens](#ipad-screens-stage-8-drafts-november-2026)). |
| `screens/Name.fold-*.dc.html`, `screens/Name.flip-*.dc.html` | The foldable layouts of Stage 13, with a `.dark` version of each (see [Foldable screens](#foldable-screens-stage-13-drafts-november-2026)). |

The `.dc.html` files were authored for a design-canvas runtime (`support.js`, not included), so they do not open as working pages on their own. Read them as a precise layout reference: structure, sizes, spacing, colours and copy are all in the inline styles and text. `Main.dc.html` also carries the intended board behaviour in its script block (count badges, undo toast, repeat-tap "×N").

## Screens

| # | File | Screen | Key behaviour |
| --- | --- | --- | --- |
| 1 | `Main.dc.html` | Log (main board) | Header card (unit, site, version, date, tester) opens Today's details. Note composer with template chips. "Last" bar shows the latest entry and today's count, and opens Review. 3 × 4 board: 11 error tiles with count badges plus Other. A tile is logged by a double-tap (two taps within 0.3 s; the haptic and the press are on the second tap). One tap logs nothing and shows a low dark card above the toast, "Double-tap to log" (2 s, at most once every 5 s; it takes no touch; the prototype shows it after a single click). The Other tile opens on one tap. Undo toast for 5 s, "×N" on repeat double-taps. Holding a tile for half a second logs it with a note: with a note typed it is logged on the same line (toast "… with note", one Undo gives the note back), with the box empty the Edit entry sheet opens on the new entry (BRD-07; the prototype shows the first). The note box says "Type a note, then hold a tile…". Tab bar: Log, Review, History, Settings. |
| 2 | `Other.dc.html` | Other error picker | Sheet with search, "Not on your board" types, board types with today's counts, and "Add a new error type". |
| 3 | `Header.dc.html` | Today's details | Tester and date (read only), unit number with fixed prefix and numeric keypad, an optional Number suffix row (None, prod, dev) that opens a short list, location list with Other, the software version with a fixed "v" and inline validation, an optional Commit field under it, and an Other versions row that opens the sheet of further labelled versions (HDR-10), "Start logging". Errors can be logged before every field is filled. |
| 4 | `ChangeVersion.dc.html` | Software version | Two plain choices: "It changed during the day" (adds a timed entry) or "I typed it wrong" (corrects, no entry). From and To, an optional Commit, time defaulting to now, and a preview of the exact log line. |
| 5 | `Review.dc.html` | Today's log | Header block and timeline in export wording, black and white only. Swipe a row for Copy and Delete. Copy-all in the navigation bar, "Share log" button. |
| 6 | `EditEntry.dc.html` | Edit entry | Sheet with Cancel and Save: error type, time, note, a preview of the shared line, and "Delete entry". The tester chose a separate sheet over editing in place. |
| 7 | `NewDay.dc.html` | New day prompt | Names the new date; warns when the open log is unshared (never shared, or changed since its last share: "has changed since it was last shared"). "Start a new log", "Share [day]'s log first", "Keep [day]'s log open". |
| 8 | `BoardSettings.dc.html` | Settings | Miniature board: hold and drag to move, tap to swap a type. Rows for error types, note templates, locations, tester, time format, and import or export of the setup, and under them, in a group of its own, About Field Test (PRF-12; only this mock-up draws the row, below the others it is under the tab bar). |

### Screens added by package 4.2 (drafts)

Each row has a light file and a dark file (`Name.dc.html`, `Name.dark.dc.html`).

| # | File | Screen | PRD | What it shows |
| --- | --- | --- | --- | --- |
| 9 | `History` | History | DAY-04 | Past logs newest first, grouped under the local date (two logs of one date under one heading), unit and place, entry count, version, and the shared state as a tick plus time or an empty circle plus "Not shared" (not colour alone). A log that was shared and changed since shows the empty circle and "Changed since sharing", and its Review line reads "Changed since sharing on 5 Nov at 16:58". A swipe reveals Share and Delete. The open log is not listed. |
| 10 | `HistoryEmpty` | History, empty | DAY-04 | The empty state with a one-line explanation. |
| 11 | `PastLogReview` | A past log's review | DAY-04 | The Review screen bound to `history.reviewModel`: back to History, copy-all, header block, rows, "Shared 5 Nov at 16:58" and "Share log again". Same black-and-white rule as Review; rows open Edit entry. |
| 12 | `DeleteLog` | Delete-log confirmation | DAY-05 | An alert naming the date, unit, place and entry count, with "Delete log" and "Cancel". Not dismissed by a tap outside it. |
| 13 | `LogBanner` | Log with empty header fields | HDR-06 | A strip inside the header card, "Not filled in yet: UNIT number, Location, Version". It sits in the card, not as a separate banner, because the board is 440 pt tall and a banner would push the fourth row under the tab bar. Tiles stay live. Binds to `session.missingFields`. |
| 14 | `TemplateValue` | Note template value prompt | NOTE-04 | A sheet over the Log screen with the template prompt, a focused field, the line it will add, and Cancel and Add. The sheet sits above the keyboard. |
| 15 | `WriteFailed` | Write failed | NFR-05 | An error banner that floats over the header card (so the board never moves), saying what was not saved and what to do. No dialog. |
| 16 | `Recovery` | Recovery notice | DS-04 | A warning banner floating over the header card with what was recovered and "Check the log in Review". Binds to `session.recoveryNotice`. |
| 17 | `HeaderNewLogRow` | Today's details, scrolled to the end | DAY-02 | The row "Start a new log for another unit or site" at the bottom (decision 8), with a one-line explanation. |
| 18 | `StartNewLogConfirm` | Start a new log, confirmation | DAY-02 | An alert: what happens to the open log, who carries over, "Start a new log", "Share this log first" (shown when unshared) and "Cancel". |
| 19 | `TimeTumbler` | Time tumbler, 24-hour | REV-02, HDR-07 | A sheet with Hours and Minutes columns, a selection band, a "Now" chip and the time as the log will show it (decision 11). VoiceOver: each column is adjustable (swipe up or down). |
| 20 | `TimeTumbler12` | Time tumbler, 12-hour with seconds | PRF-07 | Hours, Minutes, Seconds and AM/PM columns, as the chosen time format requires. |
| 21 | `ErrorTypes` | Error types editor | PRF-04 | Add row, the list with colour swatch, drag handle and Move earlier and Move later arrows (so reordering needs no drag), and a note on the 11-tile board. |
| 22 | `ErrorTypeEdit` | Rename or retire an error type | PRF-04 | A sheet with the name field and its inline refusal (duplicate name), the colour that stays with the type, and "Retire this error type". |
| 23 | `Locations` | Locations editor | PRF-03 | Add field, list with handles and Remove buttons. |
| 24 | `Templates` | Note templates list | PRF-06 | Each template with the question it asks and the line it logs ("Asks: ... Logs: ... [answer]"); "Add a template". |
| 25 | `TemplateEdit` | Edit a template | PRF-06, NOTE-04 | One sentence on what a template is; Name, Question to ask, Line in the log with an Insert answer button (the answer shows as `[answer]`), and an Example card with the line as the log will show it. |
| 26 | `TemplateEditInvalid` | Template pattern refused | PRF-06 | The same page with the inline message from `validatePattern`, no example, Save disabled. |
| 27 | `FirstLaunch` | First launch | PRF-09 | "Import a setup file" or "Set up by hand", with one line on what a setup file holds. |
| 28 | `FirstLaunchManual` | First launch, by hand | PRF-09 | Tester and UNIT prefix, then Continue. |
| 29 | `ImportExport` | Import or export | PRF-08 | The two rows, what a setup file does and does not contain, and the "Exported to Files" confirmation. |
| 30 | `ImportConfirm` | Import confirmation | PRF-08 | The counts from `importPrepared`, the warning that the setup is replaced and past logs are not, "Replace my setup" and Cancel. |
| 31 | `ImportErrors` | Import refused | PRF-08 | The core's messages in file order, "Nothing was changed", "Choose another file". Binds to `importFailed`. |
| 32 | `BoardLayoutSelected` | Board layout, a tile selected | PRF-02 | The selected miniature tile (outline, lift and a tick, not colour alone) and the Move earlier, Move later and Change error type (formerly Replace type) buttons that are the VoiceOver path. |
| 33 | `TileLabels` | Longest label, default size | NFR-02 | "Sequence Out of Order" on the board at 13.5 pt: three lines, never cut (decision 9). The dashed note is an annotation, not UI. |
| 34 | `TileLabelsLarge` | Longest label, largest size | NFR-02, NFR-07 | The same board at the 1.3 cap (17.5 pt). A tile holds four lines at that size. |

Screen 7 (`NewDay`) was already drawn, and the original eight are unchanged in light mode.

### Screens added for the board setup (drafts, November 2026)

A TestFlight user could not find how to put error types on the board: a setup made by hand left inert empty tiles, and
Replace type and the Error types list were out of sight. The owner approved four changes; these screens draw them, in
light and dark like the rest. `BoardSettings` has the new hint under the board, and `BoardLayoutSelected` names the third
button "Change error type" (it was "Replace type").

| # | File | Screen | PRD | What it shows |
| --- | --- | --- | --- | --- |
| 35 | `LogEmptyBoard` | Log, no error types on the board | BRD-01 | A card over the first three rows, "Your board is empty" and "Add error types" (to the board setup in Settings). The empty tiles show a plus; a tap on one opens the board setup at that position and records nothing. |
| 36 | `BoardSettingsEmpty` | Settings, a board with empty tiles | PRF-05 | Four types on the board. An empty position is a button in the secondary style (primaryTint fill, hairline, a plus and "Add error type" in primaryText), named "Position 5, empty. Add error type". |
| 37 | `BoardTypePicker` | Choose an error type for a tile | PRF-05 | Opened at once by an empty tile ("Add error type"), or by Change error type ("Change error type"). "New error type…" at the top, then every type with its position. |
| 38 | `ErrorTypeNewOnBoard` | New error type, for a position | PRF-04, PRF-05 | The name, then the colour the type will get, and "It goes on the board at position 5." Save makes the type and places it in one change. The Error types list's own new-type sheet shows the same colour and line, with the first empty position. |
| 39 | `ErrorTypesAdded` | Error types, after an add | PRF-04 | An information banner: "Added to the board at position 5" (the first empty tile), or "Added to Other" when the board is full. |
| 40 | `About` | About | PRF-12 | The build (name, version, build number, commit, branch or tag, date of the commit, platform, Qt, storage), the licence and the row that opens its text, the source code address, and the open-source components, each with its licence. The last row of Settings (`BoardSettings`) opens it. |
| 41 | `AboutLicence` | A licence page | PRF-12 | One component (or the app): version, licence, how it is linked, copyright and source, then the full text of each licence, as paragraphs. |

### iPad screens (Stage 8 drafts, November 2026)

The iPad layouts of Stage 8, for the owner's review. Each screen has four files:
`Name.ipad-portrait.dc.html`, `Name.ipad-landscape.dc.html`, and a `.dark` version of each. The design frame is an iPad
Air 11-inch, 820 × 1180 pt in portrait. They are generated by `tools/visual/ipad_mockups.py` from `tokens.json` and the
layout rules of the Stage 8 plan, so edit the script, not the files. `tools/visual/render_mockups.py` renders them at their
own size.

| # | Name | Screen | Portrait | Landscape |
| --- | --- | --- | --- | --- |
| 40 | `Main` | Log | The phone layout in a 680 pt column, with 218 × 152 pt tiles and 17 pt labels | The board (composer, then the 3 × 4 board) on the left, and the log (header card, today's log, Share log) on the right |
| 41 | `Review` | Today's log | A 720 pt reading column | The same |
| 42 | `Header` | Today's details | The phone's page in a 640 pt column | The same, scrolling |
| 43 | `BoardSettings` | Settings | A 640 pt column | The same |
| 44 | `History` | History | A 720 pt column | The same |
| 45 | `Other` | Other error picker | A 560 pt form sheet, centred | The same, over the side-by-side Log |
| 46 | `EditEntry` | Edit entry | A form sheet over Review | A form sheet over the side-by-side Log |
| 47 | `NewDay` | New day prompt | The phone's alert card, centred | The same |
| 48 | `FirstLaunch` | First launch | A 480 pt column, centred | The same |

### Foldable screens (Stage 13 drafts, November 2026)

The foldable layouts of Stage 13, for the owner's review. Each page has a light and a dark file.
They are generated by `tools/visual/fold_mockups.py`, which reuses the building blocks of `ipad_mockups.py`, from
`tokens.json` and the layout rules of the Stage 13 plan. To change them, edit the script, not the files. The frames are
design frames named by shape, not device specifications. On the half-folded pages the fold is an annotation (a band with a
dashed line, marked FOLD), and on the short cover screen the side status bar is a placeholder.

| # | Name | Frame | What it shows |
| --- | --- | --- | --- |
| 49 | `Main.fold-open` | Unfolded, 841 × 701 | Board and log side by side, with the tabs in a rail on the trailing edge |
| 50 | `Main.fold-open-portrait` | Unfolded, 701 × 841 | Board and log side by side, with the tab bar at the foot |
| 51 | `Main.fold-cover` | Narrow cover screen, 344 × 882 | The phone layout at a narrow width |
| 52 | `Main.fold-short` | Short cover screen, 466 × 678 | The phone layout with the rail beside the side status bar, and the toast in the Last bar's place |
| 53 | `Main.fold-book` | Half folded, book | The board in one half and the log in the other, both clear of the fold |
| 54 | `Main.fold-tabletop` | Half folded, tabletop | The board on the flat half. The upright half has the header card, the composer, a short log and the tabs. |
| 55 | `Main.flip-tabletop` | Flip phone, tabletop | The same, on a flip phone |
| 56 | `Review.fold-open` | 841 × 701 | The reading column, with the rail |
| 57 | `Header.fold-open` | 841 × 701 | Today's details in the form column, covering the tabs |
| 58 | `BoardSettings.fold-open` | 841 × 701 | Settings in the form column, with the rail |
| 59 | `Other.fold-open` | 841 × 701 | A form sheet, centred |
| 60 | `Other.fold-book` | Book | The form sheet in the trailing half |
| 61 | `EditEntry.fold-tabletop` | Tabletop | Edit entry with a note being typed. The sheet is in the upright half and the keyboard is in the flat half. |

### In-app help screens (Stage 10 drafts, November 2026)

The in-app help of Stage 10, for the owner's review before package 10.6 writes any QML. Each page has
a light and a dark file at the phone's frame (402 × 874 pt). They are generated by `tools/visual/help_mockups.py` from
`tokens.json` and the proposed wording of the help, so edit the script, not the files. The help button is one shared
component: a question mark in a 44 pt target in the trailing slot of the navigation bar, with an accessible name that
names its topic ("Help with error types"). The sheet reads in order, reflows at every text size and always keeps "Read more
in the guide" in reach. In `LogFirstRunTip` the tip card takes the place of the Last bar until it is closed, and the board
is about 14 pt shorter per tile row; the Last bar returns after Close (owner decision 5: tip on, or off).

| # | Name | Screen | What it shows |
| --- | --- | --- | --- |
| 62 | `HelpSheet` | A help sheet | The "Setting up the board" topic over Settings: five short steps, **Done**, and "Read more in the guide" with a note that the guide opens in the browser and the help works offline |
| 63 | `HelpSheetLarge` | The same, very large text | 2.2 times the text size (illustrative: the app's largest size is larger). The steps scroll and fade; the title wraps; "Read more in the guide" stays pinned below them |
| 64 | `SettingsHelp` | Settings, the Help group | **Quick help** (inside the app) and **User guide**, **Support**, **Privacy** (each marked as opening in the browser) |
| 65 | `SettingsQuickHelp` | Quick help | The topics, each opening its help sheet |
| 66 | `LogFirstRunTip` | Log, first-run tip | An information card, "Three things to know", with a Close button, above the board |
| 67 | `ErrorTypesHelp` | Error types, with help | One line at the top ("Types with a position are on the board. The rest are in Other.") and the help button |
| 68 | `ImportErrorsHelp` | Import refused, with help | A "How to fix a setup file" row that opens the setup-file page of the guide, and the help button |

As built (package 10.6, `HelpTopics`, `HelpButton`, `HelpSheet`, `FirstRunTip`): the screens are as drawn, with two
differences. The first-run tip is a card of its own (`FirstRunTip`), not a `Banner`, because a banner with a title and three
lines is 108 pt tall and the board would then fall under its 88 pt tile minimum on the 874 pt frame; the card is under 100 pt
(8 pt padding, the lines at the footnote size on a fixed pitch) and is shown only while the tiles keep that minimum beside it,
so at the larger text sizes it is not shown at all. And "three days" counts the days on which the tip was on screen, not the
days on which the person logged: the days are kept in `help-state.ini` beside the data, outside the store and the setup file.

### Interactions board and people (draft, November 2026)

The second board of the interactions design, drawn for the owner's review. Phone only; the iPad and fold layouts are package I-8. Each has a light and a dark file. Everything shown is a placeholder (Sam Example is the tester, Alex Sample and the others are people the tester has saved). The tile hues of the second board are a draft second family; they are checked by the contrast test in package I-5.

| # | File | Screen | Key behaviour |
| --- | --- | --- | --- |
| 69 | `Interactions` | Second board | Same header card, note box and Last bar as Log. A title strip ("Interactions", teal) tells the boards apart, and a swipe on it switches to Errors. Tiles are 96 pt (88 minimum) so the strip fits. A person glyph on a tile means it asks for people. Tab bar of five: Errors, Interactions, Review, History, Settings. |
| 70 | `InteractionsPicker` | Pick people | Opens after the tile is logged: Skip leaves the entry as it is, Done (n) commits the ticked people. Recent chips for the log's location, an "Everyone at North Site" row, all people with their location, "New person…". |
| 71 | `SecondBoardSettings` | Settings, second board on | A switch row "Second board: Interactions", then Interaction types, Interaction board layout, Interaction templates, People and Names in shared logs. Turning it off keeps everything. |
| 72 | `SecondBoardSettingsOff` | Settings, second board off | The default. Four tabs ("Log"), and none of the second board's rows. |
| 73 | `People` | People | Grouped by location, with when each was last used. Names stay on the device. |
| 74 | `PersonEdit` | Person | Name, location, how the name will read in a shared log (initials by default), Retire and Forget. |
| 75 | `InteractionTypeEdit` | Interaction type | Name, the line with Insert person and Insert answer, what it asks for, and an example line. |
| 76 | `ReviewInteractions` | Review with both kinds | Errors and interactions interleaved in time order, black and white, with "(person not set)" and a tap-to-add hint. |

### Interactions board on iPad and foldables (Stage 14, I-8 drafts, November 2026)

Generated by `tools/visual/interactions_mockups.py` (`--check` fails when a file differs), with the building blocks of
`ipad_mockups.py` and `fold_mockups.py`. Edit the script, not the files. Each page has a light and a dark file; they need the
owner's review. The foldable frames are the design frames of Stage 13, and the fold on the book and tabletop pages is an annotation.

| Page | Frame | What it shows |
| --- | --- | --- |
| `Interactions.ipad-portrait` | iPad portrait (Regular) | The 680 pt column, the same tile sizes as the Errors board, five tabs in the column. |
| `Interactions.ipad-landscape` | iPad landscape (Wide) | Board with its strip on the left; the log of both kinds on the right, newest in view; five tabs at the foot. |
| `Interactions.fold-open`, `.fold-open-portrait` | Unfolded | Landscape with the tab rail (five items), and portrait. |
| `Interactions.fold-book` | Half folded, book | The board in the leading half, the log in the trailing half, nothing on the fold. |
| `Interactions.fold-tabletop`, `Interactions.flip-tabletop` | Tabletop | The grid stays on the flat half at the Errors grid's height; the strip is in the upright half, and the short log has one row less. |
| `InteractionsPicker.ipad-landscape`, `.fold-book` | Picker | The person picker as a 560 pt card on the iPad, and in the half away from the fold in book posture. |

### Version 1.1 screens (drafts, December 2026)

The new screens of items 2, 3, 7 and 8 of the version 1.1 plan (`docs/plan/v1.1.md`), for the owner's review. Phone only: on
an iPad they use the column and sheet rules of the other screens. They are generated by `tools/visual/v1_1_mockups.py`
(`--check` fails when a file differs), with the building blocks of `help_mockups.py`. Edit the script, not the files.

| # | Name | Screen | What it shows |
| --- | --- | --- | --- |
| 77 | `HistoryTools` | History | Two rows above the past logs, **Error counts** and **Export as CSV** |
| 78 | `ErrorCounts` | Error counts | The errors of each type for 7 days, 30 days or all days, the most frequent first. Today's log counts too. |
| 79 | `ExportCsv` | Export as CSV | A range, or a first and a last day, with what the file will hold. **Names of people** is the setting "Names in shared logs". The row shows only when the Observations board is on. |
| 80 | `ErrorTypeDetails` | Error type | An optional phrase, with **Insert unit** so that nobody types braces, up to two details to ask for, and an example that follows the fields |
| 81 | `EntryDetails` | Details of a logged error | Opens after the tile is logged, for a type that has details. The entry is saved before the sheet opens, so **Skip**, a swipe down or a closed app loses nothing. |
| 82 | `ReviewDetails` | Today's log | The phrase in place of the name. The details are in brackets after it, an empty one is left out, and the attached note stays last. |
| 83 | `BoardLocations` | Board for | Selects the board to set up: the one for all locations, or the one of a location |
| 84 | `BoardForLocation` | Settings | A location with a board of its own. A location without one shows the common board, and the first change there makes its own. |

## Dark mode

Decision 10 of the Stage 4 plan, drawn in `*.dark.dc.html` and held in `tokens.json` under `colour.dark` and the `darkHex` of each tile. The ratios are in [`contrast.md`](contrast.md).

- **Anchors.** The plum header card `#5B2A63` and the deep blue primary keep their place. The primary button fill is a step lighter, `#2A6F96`, so it stays 3 to 1 against the near-black screen; its white label is 5.5 to 1. Links, Back, Cancel, check marks and the selected tab use `primaryText` `#8FC6E6`, because the fill colour is too dark to read as text.
- **Surfaces.** Near-black blue-grey: screen `#0E141A`, raised card `#18212A`, sheet `#141C24` with cards `#212C37` on it, so a card is lighter than what is behind it at every level.
- **Text.** `textPrimary` `#EEF2F6`, `textSecondary` `#A7B6C3`, placeholder `#93A3B0`. All 4.5 to 1 or better on every surface they sit on.
- **Tiles.** The same 11 hues at lightness 24 to 32 per cent and saturation 14 to 50 per cent, with `textPrimary` on them (7.3 to 9.1 to 1). The count badge flips to light (`#F2F4F7` with dark text) because the tiles are now the dark element. No red or green hue.
- **Other.** Stays neutral: `surface` fill and a 1.5 pt dashed `borderStrong` border (4.3 to 1 or better).
- **Review.** White on black (`#FFFFFF` on `#000000`, 21 to 1), with times and markers `#B4C0CA`. Still no colour in the list; the cards have a hairline `#2A2F34` border so they read on black.
- **Destructive.** Delete text is `#FF8F85` on a card; a Delete button or swipe action has a `#8C2A22` fill with a white label. Red is used only for destructive actions and errors, never for a tile.
- **Banners.** Three tones, each with an icon and an outline as well as a fill: information (deep blue tint), warning (dark amber), error (dark red-brown). Text on all of them is `textPrimary`.
- **Scrims** are near-black in dark mode, so a sheet or alert is lighter than the dimmed screen behind it.

How the dark variants of the original eight screens were made: each light colour was replaced by the dark token with the same role (screen, card, sheet card, text, secondary text, border, link, tile slot), with no layout change.

## The app icon

The owner drew it on paper: an "f" and a "t" (for Field Test) sharing a board of tiles, 4 × 4. It was redrawn in the style of the tiles (rounded squares with a small gap) and the colours were chosen by the owner from options built on the app's palette.

- **The "f"** is six white tiles (a stem in the left column, arms on the first and third rows), so the whole icon is one board. **The "t"** is the seven filled tiles, one of them in the notch between the arms of the "f". **Three outlined squares** are the empty tiles, one in the notch below the arms.
- **Colours:** leaf green `#4CAF6A` background, white "f", and the "t" and the outlines in `#1F303C`. White on the green is 2.8 to 1 and the "t" on the green is 5.0 to 1. The "f" was a thin outline at first, and it blurred into the background at small sizes, so it is filled: first as one solid shape, then, at the owner's choice, as tiles. The green is the owner's choice for the icon only: the tile palette above has no green, by its own rule.
- **One icon for light and dark.** The green background works in both, so there is no separate dark icon.
- `tools/store/make_app_icon.py` draws it as a 1024 px opaque PNG into `apps/app/packaging/ios/Assets.xcassets/AppIcon.appiconset`. Change the icon in the script and run it again; do not edit the PNG. `tools/store/make_play_graphics.py` makes the Google Play icon from it.
- **Android** has the same icon as an adaptive icon. `tools/store/make_android_icon.py` makes it in `apps/app/packaging/android/res`: a vector foreground, the leaf green as the background colour and a one-colour layer that Android 13 and later tint for themed icons. The board is 50 dp wide on the 108 dp canvas, so no launcher shape (circle, rounded square, squircle) cuts it. Run the script again to change it; do not edit those files. `--preview` draws it in the three shapes.
- Not yet made: the desktop tiles and window icon. Desktop is v2 (Stage 12), so they wait for its packaging; they will be made from the same drawing. The Android splash screen's colour (Stage 9, 9.7) is also not done: until then Android 12 and later show this icon on the system's default splash background.

## Review of the 4.2 drafts

1. The owner opens the `.dc.html` files (see "What is here" for how) and the dark ones beside them, checks them against the app, and asks for changes. Redrawing at this stage is cheap; rebuilding QML is not.
2. The tester approves the screens and the dark palette after the owner is satisfied. The approval is recorded by changing the first paragraph of this file and the "source" line of `tokens.json`.
3. A screen package of Stage 4 starts when the owner has approved the screens it builds (owner decision, 7 Nov 2026). The tester's approval comes from using them on TestFlight; what she asks for is fixed in a later build. The dark palette also gates the Stage 4 exit gate.
4. Package 4.1 turned the contrast table into a test (`Theme.contrastPairs` and `contrast_test.cpp`, which run every pair in both schemes). A change to a dark value updates `contrast.md` in the same pull request. The test also held the approved light palette to the same rule, and found four pairs under it: the border of the Other tile (about 2.2 to 1 on the screen, 2.4 on a card, against 3) and the placeholder text (about 4.2 to 1 in a field, 4.4 on a card, against 4.5). They were recorded in `Theme` as exceptions until the accessibility work darkened `otherTileBorder` and `borderStrong` to `#7C8B98` and `textPlaceholder` to `#637380` (`contrast.md`); no exception is left. The same work added `colourIncreasedContrast` to `tokens.json`, the colours that replace these while the system's Increase Contrast is on. Under a simulated deuteranopia the light slots 4 and 7 (aqua and steel) are 0.3 apart, which is the same colour; the label carries the meaning of a tile, never the colour.
5. Package 4.1 added to `tokens.json` what the QML needs so that it writes no literal: the colours `textOnPrimary`, `textOnHeaderCard`, `textOnDestructive` and `toastText` (white, as in `contrast.md`), the sizes `tileWidthPt` 118 and `tileMinimumPt` 88, the `scaleCap` of the four capped type roles and the range of the text scale, and starting values for the motion of a sheet, a toast, a page and a swipe, which package 4.14 recorded as desktop defaults (with the easing curves, in `motion.easing`), to be confirmed on the iPhone in 4.18; `motion.curves` holds them.

## Human factors behind the layout

- **Thumb zone.** The board fills the lower part of the screen for one-handed use; the rarely changed header sits at the top.
- **Spatial memory.** Fixed positions and a colour per error type let the tester find a tile without reading. Colours follow the type when the board is reordered.
- **No interruptions on capture.** A tap never opens a dialog. Feedback is immediate from the second tap of a double-tap (haptic, press animation, "Last" bar) and the undo toast confirms what was logged and when. One tap logs nothing, which is the point: it only says "Double-tap to log".
- **Slip detection.** A double-tap on the same tile while its toast is visible shows "×2", making a repeated entry obvious. (A single accidental tap no longer logs: the double-tap of 4.17a, `motion.doubleTapMs`.)
- **Recognition over recall.** Template chips start common notes; Other lists every type with search.
- **Correct later, not now.** Edits and deletes live on the review screen; destructive actions are behind a swipe or a separate button.
- **Plain-language branching.** The version-change sheet asks what happened in the tester's words and previews the line it will write.
- **Protect the end-of-day hand-off.** The new-day prompt flags an unshared log and offers to share it first.

## Decisions taken during design review

- Board is 3 columns × 4 rows in portrait (the original concept was 4 × 3 landscape); 4 columns would break the 88 pt minimum and truncate labels.
- Template chip names: "Began task" and a second template (the real name is in the private configuration).
- Editing uses a separate sheet (screen 6), not in-place editing.
- The log and review text is black and white; only the tiles are coloured.

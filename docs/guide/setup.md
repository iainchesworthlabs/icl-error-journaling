# Setting up the board

Use **Settings** to change the tiles on the board, your error types, locations and note templates, and your name and unit
prefix.

| To change | Go to |
|---|---|
| The tiles on the board and their positions | [Your board](#your-board) |
| The errors that you can log | [Error types](#error-types) |
| The locations and the unit suffixes | [Locations and number suffixes](#locations-and-number-suffixes) |
| The notes that you log frequently | [Note templates](#note-templates) |
| Your name, the prefix and the totals line | [Your name, prefix and totals](#your-name-prefix-and-totals) |
| The full setup, for a team | [Importing and exporting a setup file](#importing-and-exporting-a-setup-file) |
| The optional second board | [The second board: Observations](#the-second-board-observations-optional) |

![The Settings screen. At the top is Board for, set to All locations, then a miniature of the tiles. Below are Error types, Note templates, Locations and Number suffixes.](img/board-settings.png){ width="270" }

## Your board

**Your board** at the top of Settings is a small copy of the tiles on the Log screen. The board has a maximum of 11 error types
and the **Other…** tile. You cannot move the **Other…** tile.

- **To move a tile:** hold the tile and drag it to a different position. The type keeps its colour.
- **To change the type of a tile:** tap the tile, then select a type from the list. If that type is on the board, the two tiles
  interchange positions.
- **To use an empty position:** tap the **+** in that position. Then select a type, or select **New error type…** to make one.

![The Add error type sheet: New error type at the top, then the list of error types, each with its position on the board or Not on the board.](img/board-type-picker.png){ width="270" }

### A board for one location

All locations use the same board until you give a location its own board. This row shows only if you have locations.

1. Tap **Board for** above the tiles, and select the location. Then tap **Done**.
2. Change a tile. The location then gets its own copy of the board.

![The Board for sheet: All locations, North Site, which has its own board, and South Site, which uses the board for all locations.](img/board-for.png){ width="270" }

The Log screen shows the board of the location in [Today's details](todays-details.md). The error types are the same for all
locations, so your logs and counts do not change. To remove the board of a location, tap **Use the board for all locations here**.

## Error types

**Error types** shows all the errors that you can log. To add a type, tap **Add an error type**. The first 11 types in the list
are on the board, in the same sequence. The other types are in **Other** on the Log screen.

- **Sequence:** drag the handle, or use the arrows.
- **Name and colour:** tap a type to change its name or its colour.
- **Retire:** use this for a type that is not necessary now. The app removes the type from the board and from Other. The type
  stays on the entries that you logged before.

![The Error types list: Add an error type, then the types on the board with arrows to move them.](img/error-types.png){ width="270" }

### A phrase in the log

The log shows the name of the error type. To show different words, tap the type and fill in **Phrase in the log**. Tap **Insert
unit** to put `[unit]` in the phrase. The log then shows the unit in that position.

For example, the phrase "[unit] gave a wrong response" becomes `UNIT-27 gave a wrong response`. The tile, the totals and **Error
counts** continue to show the name.

### Details to ask for

An error type can ask for a maximum of two details after you log it, for example **Expected** and **Actual**. Tap the type and
type the names in **Details to ask for**. The **Example** shows how the line will look. See
[A day of logging](logging.md#details-of-an-error).

![The Error type sheet: the name, the phrase in the log with an Insert unit button, the two details to ask for and an example of the line.](img/error-type-edit.png){ width="270" }

!!! note "Setup files and version 1.0"
    Version 1.0 of the app does not accept a setup file that has a phrase, details or a board for one location. Before you send such
    a file, make sure that each person has version 1.1.

## Locations and number suffixes

**Locations** are the sites where you do tests, for example North Site. Today's details shows them as the options for Location.
**Number suffixes** are the options for the Number suffix in Today's details, for example `prod` and `dev`. The first option is
always **None**.

## Note templates

A template is a note that you log frequently. Tap its chip above the note field on the Log screen and answer its question. The
app adds the line to the log.

![The list of note templates: Began task, which asks Which task and logs Began task and the answer, and Entered room, which asks Which room.](img/templates.png){ width="270" }

Each template has three parts:

- **Name:** the text on the chip on the Log screen.
- **Question to ask:** the question that the app shows when you tap the chip, for example "Which task?".
- **Line in the log:** the text that the app writes. Tap **Insert answer** to put `[answer]` in the line, for example
  "Began task [answer]". The **Example** at the bottom of the screen shows how the line will look.

![The template editor for Began task, with Name, Question to ask, Line in the log, an Insert answer button and an example of the line.](img/template-edit.png){ width="270" }

## Your name, prefix and totals

- The app asks for **Tester** and **Unit prefix** the first time that you open it. They are in the header of each log.
- **Include a totals line** adds a line at the end of a shared log. The line has the count of each error type. If the log has
  observations, a second line has the count of each observation type.
- **Time format** and **Error prefix** are lower in the list. The error prefix is the marker before each error (`T|` is the
  default). Change it only if the tool that reads your log uses a different marker.

## Importing and exporting a setup file

Use **Import or export** in Settings to move your setup to a different device or person.

![The Import or export screen: Import a setup file and Export this setup, and a note that a setup file does not contain logs.](img/import-export.png){ width="270" }

- **Export this setup…** makes a setup file and opens the share sheet or the file picker.
- **Import a setup file…** reads a file. The app shows the contents of the file first.

![The Import this setup screen: counts of error types, locations and note templates, and a warning that this replaces your current setup, with a Replace my setup button.](img/import-confirm.png){ width="270" }

!!! warning "An import replaces your setup"
    When you import a file, it replaces your board, locations, templates and preferences. Past logs do not change. A setup file
    does not contain logs.

If the file has errors, the app shows all of them in the sequence of the file. It does not change your setup.

![The import errors screen: a list of problems found in the file, each with its position and how to correct it.](img/import-errors.png){ width="270" }

[The setup file](setup-file.md) explains all the keys and all the messages, for the person who prepares the file.

## The second board: Observations (optional)

The app can show a second board, **Observations**, for the work that you did. It is **off** until you set it to on. When it is
off, the app has four tabs, and the first tab is **Log**.

To use it, open **Settings** and set **Second board: Observations** to on. This switch is in the **Second board** group, above
the list of setup rows. The app then shows a fifth tab, **Observations**, and the name of the first tab becomes **Errors**. The
tabs are **Errors**, **Observations**, **Review**, **History** and **Settings**.

- The header card, the note field and the **Last** bar are the same on the two boards. Thus, there is only one draft of a note,
  and **Last** shows the latest entry from the two boards.
- The Observations board has a strip with its name, and its tiles have different colours from the Errors board. The tab, the
  strip and the label of each tile also identify the board. Do not identify the board only by its colour.
- To change to the other board, tap its tab, or swipe along the **Observations** strip. A swipe in a different area does not
  change the board.
- The app opens on the board that you used last.
- At first, the board has no observation types and is empty. Tap **Add observation types** to make them. You can also import a
  setup file with `observation_types` (or `interaction_types`, the name in older files).

!!! note "When you set it to off, the app does not delete your data"
    The app hides the tab and the board. The entries stay in the log, in Review and in History, and the app keeps your
    observation types. If you are on the Observations board, the app goes to the Errors board.

### Setting up the Observations board

When the second board is on, the **Second board** group in **Settings** has two more rows: **Observation types** and
**People**. If there are no observation types, the editor opens when you set the switch to on. You can also tap **Add
observation types** on the empty board.

**Observation types** operates the same as **Error types**. Tap **Add an observation type** and type a name. You can also add a
**Line in the log**:

- Tap **Insert person** to put **[person]** in the line, for example “Paired with [person]”. After you log a type with
  **[person]**, the app asks for the person. If a type does not have **[person]**, the app does not ask for a person.
- Tap **Insert answer** to put **[answer]** in the line, for example “Began task [answer]”. After you log the type, the app
  asks for the answer.
- If there is no line, the log shows the name of the type.

The line is the template of the type. There is no other list of observation templates. For example, “Paired with [person]”
becomes “Paired with Alex Sample” when you select Alex Sample.

The small board at the top shows the 11 tiles. Tap a tile to move it or to change its type, or hold and drag it. Tap an empty
tile to add a type. In the list below, the first 11 types are on the board, in the same sequence. To change the sequence, drag
the handle or use the arrows. The other types are in **Other…**. When you retire a type, the app removes it from the board. The
type stays on the entries that you logged before.

### People

**People** contains the names for an observation. These names are optional. If a type does not have **[person]** in its line, the
app does not ask for a person. In **Settings**, **Second board**, tap **People**:

- To add a person, type a name in **New person** and tap **Add person**. If the person is always at one location, select that
  location. In the picker, **Everyone** selects all the people at the current location. A name has a maximum of 60 characters,
  and two people cannot have the same name.
- To **rename** a person, tap the name. The entries with that person show the new name.
- To change the location of a person, tap the name. Below **Location**, select a different location or **No location**, then tap
  **Save**. The entries that you logged before do not change. The location only controls the people that **Everyone** selects.
- **Retire** removes a person from the picker. The person stays on the entries that you logged before. To undo this, tap
  **Bring back**.
- **Forget** permanently removes a name, after you confirm. The entries stay and show “someone”.

Names stay on the device and are not in a setup file.

**Names in shared logs** (also in the **Second board** group) controls how a shared or copied log shows the name of a person. The
options are **Initials** (the default, for example “A.S.”), **Full name**, or **Someone** for no name. This also applies when you
share a past log again. **Review** and the **Observations** board always show the full name, because they stay on the device.

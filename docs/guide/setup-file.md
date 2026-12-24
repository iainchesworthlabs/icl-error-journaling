# The setup file

A setup file holds everything about how you work that is not in a day's log: your name, the unit prefix, the error types
and where they sit on the board, your places, your note templates, the observation types of the second board and your time format. It is a plain text file with the
extension `.ejconfig`. You can export one from the app, change it in a text editor and import it again, or prepare one for
someone else.

On an iPhone or iPad a setup file sent by AirDrop opens in the app and starts the import. A file saved in Files opens
the same way when you tap it.

A setup file has **no logs** in it. Importing one replaces your setup and leaves every past log as it is.

This page is for whoever prepares a file. If you only set up the board in the app, you do not need it.

## A complete example

The file below is the sample setup that the app's tests use. All the names in it are made up.

```json
{
  "schema_version": 1,
  "preferences": {
    "facilitator": "Sam Example",
    "unit_prefix": "UNIT",
    "time_format": {
      "style": "24h",
      "seconds": false,
      "meridiem": "upper"
    },
    "include_totals": false
  },
  "error_types": [
    {
      "id": "00000000-0000-4000-8000-0000000000a1",
      "name": "Wrong Response",
      "retired": false,
      "board_position": 1
    },
    {
      "id": "00000000-0000-4000-8000-0000000000a2",
      "name": "Sequence Out of Order",
      "retired": false,
      "board_position": 2
    },
    {
      "id": "00000000-0000-4000-8000-0000000000a3",
      "name": "Incorrect Action",
      "retired": false,
      "board_position": 3
    },
    {
      "id": "00000000-0000-4000-8000-0000000000a4",
      "name": "Audio Dropout",
      "retired": false,
      "board_position": 4
    },
    {
      "id": "00000000-0000-4000-8000-0000000000a5",
      "name": "Step Skipped",
      "retired": false,
      "board_position": 5
    },
    {
      "id": "00000000-0000-4000-8000-0000000000a6",
      "name": "Lost Connection",
      "retired": false,
      "board_position": 6
    },
    {
      "id": "00000000-0000-4000-8000-0000000000a7",
      "name": "WiFi Connect Failed",
      "retired": false,
      "board_position": 7
    },
    {
      "id": "00000000-0000-4000-8000-0000000000a8",
      "name": "Stopped Responding",
      "retired": false,
      "board_position": 8
    },
    {
      "id": "00000000-0000-4000-8000-0000000000a9",
      "name": "Timed Out",
      "retired": false,
      "board_position": 9
    },
    {
      "id": "00000000-0000-4000-8000-0000000000aa",
      "name": "Slow Response",
      "retired": false,
      "board_position": 10
    },
    {
      "id": "00000000-0000-4000-8000-0000000000ab",
      "name": "Unexpected Stop",
      "retired": false,
      "board_position": 11
    }
  ],
  "locations": [
    {
      "id": "00000000-0000-4000-8000-0000000000b1",
      "name": "North Site",
      "sort_order": 1,
      "retired": false
    },
    {
      "id": "00000000-0000-4000-8000-0000000000b2",
      "name": "South Site",
      "sort_order": 2,
      "retired": false
    }
  ],
  "note_templates": [
    {
      "id": "00000000-0000-4000-8000-0000000000c1",
      "name": "Began task",
      "value_prompt": "Which task?",
      "output_pattern": "Began task {value}",
      "icon": "list",
      "sort_order": 1
    },
    {
      "id": "00000000-0000-4000-8000-0000000000c2",
      "name": "Entered room",
      "value_prompt": "Which room?",
      "output_pattern": "Entered {value}",
      "icon": "speech",
      "sort_order": 2
    }
  ],
  "observation_types": [
    {
      "id": "00000000-0000-4000-8000-0000000000d1",
      "name": "Paired with",
      "retired": false,
      "board_position": 1,
      "line_pattern": "Paired with {person}"
    },
    {
      "id": "00000000-0000-4000-8000-0000000000d2",
      "name": "Began task",
      "retired": false,
      "board_position": 2,
      "line_pattern": "Began task {value}"
    },
    {
      "id": "00000000-0000-4000-8000-0000000000d3",
      "name": "Entered room 1",
      "retired": false,
      "board_position": 3
    },
    {
      "id": "00000000-0000-4000-8000-0000000000d4",
      "name": "Assigned",
      "retired": false,
      "board_position": 4,
      "line_pattern": "Assigned {person} {value}"
    },
    {
      "id": "00000000-0000-4000-8000-0000000000d5",
      "name": "Start task",
      "retired": false,
      "board_position": 5
    },
    {
      "id": "00000000-0000-4000-8000-0000000000d6",
      "name": "End task",
      "retired": false,
      "board_position": 6
    }
  ]
}
```

## The rules for the whole file

- The file is text in UTF-8 and is JSON: names and text in double quotes, entries in `[ ... ]`, objects in `{ ... }`,
  commas between entries and none after the last one.
- The file can be at most 1 MiB, and each list can hold at most 500 entries.
- Every key is spelled exactly as below. **A key the app does not know is an error**, so a typo is found, not ignored.
- Every key marked *required* must be there. The three lists (`error_types`, `locations`, `note_templates`) are required
  but can be empty: `[]`.
- Text is never blank, and is at most the length in the tables.
- Every `id` is a unique identifier in the form `0f8fad5b-d9cb-469f-a165-70867728950e` (8-4-4-4-12 hexadecimal digits),
  not all zeros and used once in its list. The app keeps an entry's id when you export and import again, so do not change the ids in a file
  you exported. Make a new id for each new entry.
- Names must be different within a list, ignoring capitals, among entries that are not retired. A template's name must
  differ from every other template's.

| Limit | Value |
|---|---|
| <!-- limit:CONFIG_SCHEMA_VERSION --> The version number in `schema_version` | 1 |
| <!-- limit:CONFIG_MAX_BYTES --> Size of the file | 1,048,576 bytes (1 MiB) |
| <!-- limit:CONFIG_MAX_ENTRIES_PER_LIST --> Entries in one list | 500 |
| <!-- limit:CONFIG_BOARD_POSITIONS --> Tiles on the board (positions 1 to 11) | 11 |

## The top level

<!-- fields: top -->

| Key | Needed | What it is | Allowed |
|---|---|---|---|
| `schema_version` | Required | The version of the file format. | The number 1. A file with a higher number was made by a newer app; update the app. |
| `preferences` | Required | Your name, unit prefix and display choices. | An object, below. |
| `error_types` | Required | The error types. | A list, below. It may be empty. |
| `locations` | Required | The places you work in. | A list, below. It may be empty. |
| `note_templates` | Required | The quick notes. | A list, below. It may be empty. |
| `observation_types` | Optional | The tiles of the second board, Observations. | A list, below. It may be empty. Without this key your observation types are left as they are. With no types at all, the Observations board is empty: the app has no observation types of its own. |
| `interaction_types` | Optional | The earlier name of `observation_types`, from files made before the board was renamed. | The same list. The app still reads it. Use only one of the two keys: a file with both is refused. The app writes `observation_types`. |

## Preferences

<!-- fields: preferences -->

| Key | Needed | What it is | Allowed |
|---|---|---|---|
| `facilitator` | Required | Your name, as it appears in the header of a log. | Text, up to 200 characters. |
| `unit_prefix` | Required | The letters before a unit's number. The app adds the dash and the number: `UNIT-27`. | Text, up to 20 characters, without `-` or `#`. |
| `unit_environments` | Optional | The environments the unit picker offers in Today's details, in the order shown. "None" is always the first choice and is not in the list. | A list of names, not empty, up to 500 of them, each up to 20 characters of lower-case letters, digits and dashes, not starting or ending with a dash, each used once. Without this key the choices are `prod` and `dev`. |
| `time_format` | Optional | How times are shown and shared. | An object, below. Without it: 24-hour clock, no seconds. |
| `include_totals` | Optional | Whether a shared log ends with a totals line, per error type. | `true` or `false`. Without it: `false`. |
| `error_prefix` | Optional | The text before the error name on each error line of a shared log. | Text, up to 12 characters, on one line; may be empty. Without it: `T|`. |
| `observations_board_enabled` | Optional | Whether the second board, Observations, is on. | `true` or `false`. Without it, the app leaves its own setting as it is (it is off until someone turns it on). |
| `interactions_board_enabled` | Optional | The earlier name of `observations_board_enabled`, from files made before the board was renamed. | The same. The app still reads it. Use only one of the two keys: a file with both is refused. The app writes `observations_board_enabled`. |

### Time format

<!-- fields: preferences.time_format -->

| Key | Needed | What it is | Allowed |
|---|---|---|---|
| `style` | Optional | The clock. | `"24h"` or `"12h"`. Without it: `"24h"`. |
| `seconds` | Optional | Whether times show seconds. | `true` or `false`. Without it: `false`. |
| `meridiem` | Optional | The capitals of AM and PM on a 12-hour clock. | `"upper"` or `"lower"`. Without it: `"upper"`. |

## Error types

Each entry in `error_types` is one kind of error. A type with a `board_position` has a tile on the board; the others are
found under Other.

<!-- fields: error_types -->

| Key | Needed | What it is | Allowed |
|---|---|---|---|
| `id` | Required | The type's identifier. | See the rules above. |
| `name` | Required | What the tile and the shared log call it. | Text, up to 200 characters. |
| `retired` | Optional | A retired type is one you no longer use. It has no tile on the board. | `true` or `false`. Without it: `false`. |
| `board_position` | Optional | Which of the 11 tiles on the board this type has. | A whole number from 1 to 11. Each position is used by one type that is not retired. A retired type keeps its number and is left out of the board. |
| `export_phrase` | Optional | What the log writes in place of the name, for example `{unit} gave a wrong response`. From version 1.1 of the app: an earlier version refuses a file with this key. | Text, up to 500 characters, with `{unit}` at most once. Write `{{` or `}}` for a brace that is part of the phrase. No other placeholder is allowed. Without it, the log writes the name. |
| `details` | Optional | What the app asks for after it logs the error, for example `["Expected", "Actual"]`. From version 1.1 of the app: an earlier version refuses a file with this key. | A list of up to 2 names, each used once, on one line, up to 40 characters. Without it, the app asks for nothing. |

## Locations

<!-- fields: locations -->

| Key | Needed | What it is | Allowed |
|---|---|---|---|
| `id` | Required | The place's identifier. | See the rules above. |
| `name` | Required | What Today's details shows, for example "North Site". | Text, up to 200 characters. |
| `sort_order` | Optional | Where the place is in the list: the lowest first. | A whole number from -1,000,000 to 1,000,000. Without it: 0. |
| `retired` | Optional | A retired place is one you no longer use. | `true` or `false`. Without it: `false`. |
| `board` | Optional | A board for this place only, in the order of the tiles. From version 1.1 of the app: an earlier version refuses a file with this key. | A list of up to 11 entries. Each is the `id` of an error type in this file, used once, or `null` for an empty tile. Without it, the place uses the `board_position` of each error type. |

## Note templates

A template is a quick note. In the app you give it a name (the chip on the Log screen), a question to ask, and the line
that goes in the log, with an Insert answer button for the answer.

<!-- fields: note_templates -->

| Key | Needed | What it is | Allowed |
|---|---|---|---|
| `id` | Required | The template's identifier. | See the rules above. |
| `name` | Required | The text on the chip. In the app: Name. | Text, up to 200 characters. |
| `value_prompt` | Required | What you are asked when you tap the chip. In the app: Question to ask. | Text, up to 200 characters. |
| `output_pattern` | Required | The line that goes in the log. In the app: Line in the log. It must have `{value}` once, where the answer goes. | Text, up to 500 characters. Write `{{` or `}}` for a brace that is part of the line. No other placeholder is allowed. |
| `icon` | Optional | The picture on the chip. A name the app has no picture for shows the standard one. | Up to 32 characters of lower-case letters, digits and dashes. |
| `sort_order` | Optional | Where the chip is in the list: the lowest first. | A whole number from -1,000,000 to 1,000,000. Without it: 0. |

## Observation types

Each entry in `observation_types` (or in `interaction_types`, its earlier name) is one tile of the second board, Observations. It works like an error type, with one
addition: a type can have the line that goes in the log, with `{person}` where the people go and `{value}` where a typed
answer goes. The line takes the place of a separate template. A type with no `line_pattern` shows as its name. The app
works out from the line whether to ask for a person, for text or for nothing after a tap.

**People are never in a setup file.** A name list stays on the device where it was typed. A file with a `people` or
`residents` key is refused.

<!-- fields: observation_types -->

| Key | Needed | What it is | Allowed |
|---|---|---|---|
| `id` | Required | The type's identifier. | See the rules above. |
| `name` | Required | What the tile and the shared log call it. | Text, up to 200 characters. |
| `retired` | Optional | A retired type is one you no longer use. It has no tile on the board. | `true` or `false`. Without it: `false`. |
| `board_position` | Optional | Which of the 11 tiles on the board this type has. | A whole number from 1 to 11. Each position is used by one type that is not retired. A retired type keeps its number and is left out of the board. |
| `line_pattern` | Optional | The line that goes in the log, for example `Paired with {person}` or `Began task {value}`. | Text, up to 500 characters, with `{person}` at most once and `{value}` at most once. Write `{{` or `}}` for a brace that is part of the line. No other placeholder is allowed. |

## When the app refuses a file

The app reads the whole file and lists every problem, in the order they appear in the file, and changes nothing until the
file has none. Each message names where the problem is and says how to fix it. The messages fall into these kinds.

<!-- messages: the kinds of problem, by the code the app gives them -->

| Kind | What it means | What to do |
|---|---|---|
| <!-- code:MALFORMED_JSON --> Not valid JSON | The file cannot be read as JSON, or is larger than 1 MiB. The message gives the place. | Open the file in a text editor and look at that spot for a missing comma, quote or bracket. Check that it is the right file. |
| <!-- code:WRONG_TYPE --> Wrong kind of value | A value is text where a number, a list or true/false is wanted, or the other way round. | Use the kind the tables above give for that key. |
| <!-- code:MISSING_FIELD --> A required key is missing | The key is not in the file or is `null`. | Add it. |
| <!-- code:UNKNOWN_FIELD --> A key the app does not use | A typo, or a key from another tool. | Remove it, or correct the spelling. |
| <!-- code:UNSUPPORTED_VERSION --> A newer file | `schema_version` is higher than the app reads. | Update the app, then import the file again. |
| <!-- code:DUPLICATE --> Used twice | Two entries have the same id or name, two types on the board have the same position, the `board` of a place has a type twice, or the `details` of an error type have a name twice. | Give each entry its own id, name or position, or mark one as retired. Put a type once on a board, and a name once in `details`. |
| <!-- code:OUT_OF_RANGE --> Outside what is allowed | A value is blank, too long, too small or large, or not one of the choices. | Use a value that the tables above allow. |
| <!-- code:BAD_PATTERN --> A line that does not work | A template's `output_pattern`, an observation type's `line_pattern` or an error type's `export_phrase` is wrong. | See the next table. |
| <!-- code:BAD_ID --> Not an identifier | An `id` is not 8-4-4-4-12 hexadecimal digits, or is all zeros, or the `board` of a place names a type that is not in the file. | Make a new one, or use the `id` of an error type in the file. |

Some of these problems the app also says in its own words, with the entry's number in its list:

| Problem | What the app says | What to do |
|---|---|---|
| <!-- problem:OTHER --> Anything else | The message above, as written. | Follow it. |
| <!-- problem:EMPTY --> Missing or blank | A required value is not there or is empty. | Fill it in. |
| <!-- problem:TOO_LONG --> Too long | A text is longer than its limit. | Shorten it to the limit in the tables. |
| <!-- problem:NAME_TAKEN --> Name used twice | Another entry has the same name. | Rename one, or retire one. |
| <!-- problem:POSITION_TAKEN --> Position used twice | Two types that are not retired have the same board position. | Give each its own position from 1 to 11. |
| <!-- problem:NO_PLACEHOLDER --> No answer in the line | A template's line has no `{value}`. | Put `{value}` where the answer should go, for example `Began task {value}`. |
| <!-- problem:STRAY_BRACE --> A stray brace | A `{` or `}` is not closed or doubled. | Write `{{` or `}}` for a brace that is part of the line, and close every `{value}`. |
| <!-- problem:UNKNOWN_PLACEHOLDER --> An unknown placeholder | The line has a placeholder the app does not know. | In a template use only `{value}`; in an observation type use only `{person}` and `{value}`; in an error type use only `{unit}`. |
| <!-- problem:REPEATED_PLACEHOLDER --> A placeholder twice | An observation type's line has `{person}` or `{value}` more than once, or an error type's phrase has `{unit}` more than once. | Use each at most once. |
| <!-- problem:PEOPLE_IN_FILE --> People in the file | The file has a `people` or `residents` key. A setup file never holds people. | Remove it. Add people in the app. |

## Keeping the file out of the wrong hands

A real setup file names your people and places. Do not post it, attach it to a support request or put it in a public
place. The [demo setup file]({{ site_url }}demo/demo-setup.ejconfig) has made-up names and is safe to share.

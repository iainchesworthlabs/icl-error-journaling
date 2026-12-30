# The setup file

A setup file contains your setup:

- your name, the unit prefix and the time format
- the error types and their positions on the board
- the locations and the note templates
- the observation types of the second board.

It is a plain text file with the extension `.ejconfig`. You can export a file from the app, change it in a text editor and import
it again. You can also prepare a file for a different person.

If you send a setup file to an iPhone or iPad with AirDrop, it opens in the app and starts the import. If the file is in Files, tap
it to do the same.

A setup file does **not contain logs**. When you import a file, it replaces your setup. Your past logs do not change.

This page is for the person who prepares a file. If you set up the board only in the app, this page is not necessary.

## A complete example

This file is the sample setup for the tests of the app. The names in it are not real.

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

- The file is JSON text in UTF-8. Put names and text in double quotes, lists in `[ ... ]` and objects in `{ ... }`. Put a comma
  between entries, but not after the last entry.
- The file has a maximum of 1 MiB, and each list has a maximum of 500 entries.
- Use the exact spelling of each key on this page. **A key that the app does not know is an error.** Thus, the app finds spelling
  errors.
- The file must have all the *required* keys. The three lists (`error_types`, `locations`, `note_templates`) are required, but they
  can be empty: `[]`.
- A text value must not be blank. The tables give its maximum length.
- Each `id` is a unique identifier in the form `0f8fad5b-d9cb-469f-a165-70867728950e` (8-4-4-4-12 hexadecimal digits). It must not
  be all zeros, and you can use it only one time in its list. The app keeps the id of an entry when you export and import it. Do not
  change the ids in a file that you exported. Make a new id for each new entry.
- In a list, two entries that are not retired cannot have the same name. Capital letters do not make a name different. Two templates
  cannot have the same name.

| Limit | Value |
|---|---|
| <!-- limit:CONFIG_SCHEMA_VERSION --> The version number in `schema_version` | 1 |
| <!-- limit:CONFIG_MAX_BYTES --> Size of the file | 1,048,576 bytes (1 MiB) |
| <!-- limit:CONFIG_MAX_ENTRIES_PER_LIST --> Entries in one list | 500 |
| <!-- limit:CONFIG_BOARD_POSITIONS --> Tiles on the board (positions 1 to 11) | 11 |

## The top level

<!-- fields: top -->

| Key | Necessary | Function | Permitted values |
|---|---|---|---|
| `schema_version` | Required | The version of the file format. | The number 1. If the number is higher, a newer app made the file. Update the app. |
| `preferences` | Required | Your name, the unit prefix and your preferences. | An object, below. |
| `error_types` | Required | The error types. | A list, below. It can be empty. |
| `locations` | Required | The locations where you do tests. | A list, below. It can be empty. |
| `note_templates` | Required | The note templates. | A list, below. It can be empty. |
| `observation_types` | Optional | The tiles of the second board, Observations. | A list, below. It can be empty. Without this key, your observation types do not change. If there are no types, the Observations board is empty. The app does not contain observation types. |
| `interaction_types` | Optional | The previous name of `observation_types`, in older files. | The same list. The app can read it. Use only one of the two keys. The app does not import a file that has both. The app writes `observation_types`. |

## Preferences

<!-- fields: preferences -->

| Key | Necessary | Function | Permitted values |
|---|---|---|---|
| `facilitator` | Required | Your name, as the header of a log shows it. | Text, a maximum of 200 characters. |
| `unit_prefix` | Required | The letters before the number of a unit. The app adds the dash and the number: `UNIT-27`. | Text, a maximum of 20 characters, without `-` or `#`. |
| `unit_environments` | Optional | The options for the number suffix in Today's details, in the same sequence. The first option is always "None", and it is not in the list. | A list with a minimum of one name and a maximum of 500. Each name has a maximum of 20 characters: lower-case letters, digits and dashes. A name cannot start or end with a dash. Use each name one time. Without this key, the options are `prod` and `dev`. |
| `time_format` | Optional | How the app shows the time. | An object, below. Without this key: 24-hour clock, no seconds. |
| `include_totals` | Optional | If a shared log ends with a totals line. | `true` or `false`. Without this key: `false`. |
| `error_prefix` | Optional | The text before the name of the error on each error line of a shared log. | Text, a maximum of 12 characters, on one line. It can be empty. Without this key: `T|`. |
| `observations_board_enabled` | Optional | If the second board, Observations, is on. | `true` or `false`. Without this key, the setting in the app does not change (it is on in a new installation). |
| `interactions_board_enabled` | Optional | The previous name of `observations_board_enabled`, in older files. | The same. The app can read it. Use only one of the two keys. The app does not import a file that has both. The app writes `observations_board_enabled`. |

### Time format

<!-- fields: preferences.time_format -->

| Key | Necessary | Function | Permitted values |
|---|---|---|---|
| `style` | Optional | The clock. | `"24h"` or `"12h"`. Without this key: `"24h"`. |
| `seconds` | Optional | If the time shows seconds. | `true` or `false`. Without this key: `false`. |
| `meridiem` | Optional | Upper-case or lower-case AM and PM on a 12-hour clock. | `"upper"` or `"lower"`. Without this key: `"upper"`. |

## Error types

Each entry in `error_types` is one type of error. A type with a `board_position` has a tile on the board. The other types are in
Other.

<!-- fields: error_types -->

| Key | Necessary | Function | Permitted values |
|---|---|---|---|
| `id` | Required | The identifier of the type. | See the rules above. |
| `name` | Required | The text on the tile and in the shared log. | Text, a maximum of 200 characters. |
| `retired` | Optional | A retired type is a type that you do not use now. It has no tile on the board. | `true` or `false`. Without this key: `false`. |
| `board_position` | Optional | The position of the type on the board (11 tiles). | A whole number from 1 to 11. Two types that are not retired cannot have the same position. A retired type keeps its number, but it is not on the board. |
| `export_phrase` | Optional | The text that the log shows in place of the name, for example `{unit} gave a wrong response`. This key is for version 1.1 of the app or later. An earlier version does not accept a file with this key. | Text, a maximum of 500 characters. You can use `{unit}` one time. To show a curly bracket in the log, write `{{` or `}}`. Other placeholders are not permitted. Without this key: the log shows the name. |
| `details` | Optional | The data that the app asks for after it logs the error, for example `["Expected", "Actual"]`. This key is for version 1.1 of the app or later. An earlier version does not accept a file with this key. | A list of a maximum of 2 different names. Each name is on one line and has a maximum of 40 characters. Without this key: the app does not ask for data. |

## Locations

<!-- fields: locations -->

| Key | Necessary | Function | Permitted values |
|---|---|---|---|
| `id` | Required | The identifier of the location. | See the rules above. |
| `name` | Required | The text in Today's details, for example "North Site". | Text, a maximum of 200 characters. |
| `sort_order` | Optional | The position of the location in the list. The lowest number is first. | A whole number from -1,000,000 to 1,000,000. Without this key: 0. |
| `retired` | Optional | A retired location is a location that you do not use now. | `true` or `false`. Without this key: `false`. |
| `board` | Optional | A board for this location only, in the sequence of the tiles. This key is for version 1.1 of the app or later. An earlier version does not accept a file with this key. | A list of a maximum of 11 entries. Each entry is the `id` of an error type in this file, or `null` for an empty tile. You can use each `id` one time. Without this key: the location uses the `board_position` of each error type. |

## Note templates

A template is a note that you log frequently. It has a name (the text on the chip), a question, and the line that the app adds to the
log.

<!-- fields: note_templates -->

| Key | Necessary | Function | Permitted values |
|---|---|---|---|
| `id` | Required | The identifier of the template. | See the rules above. |
| `name` | Required | The text on the chip. In the app: Name. | Text, a maximum of 200 characters. |
| `value_prompt` | Required | The question that the app shows when you tap the chip. In the app: Question to ask. | Text, a maximum of 200 characters. |
| `output_pattern` | Required | The line that the app adds to the log. In the app: Line in the log. It must have `{value}` one time, in the position of the answer. | Text, a maximum of 500 characters. To show a curly bracket in the log, write `{{` or `}}`. No other placeholder is permitted. |
| `icon` | Optional | The picture on the chip. If the app does not have a picture with this name, it shows the default picture. | A maximum of 32 characters: lower-case letters, digits and dashes. |
| `sort_order` | Optional | The position of the chip in the list. The lowest number is first. | A whole number from -1,000,000 to 1,000,000. Without this key: 0. |

## Observation types

Each entry in `observation_types` (or in `interaction_types`, its previous name) is one tile of the second board, Observations. It
has the same keys as an error type, and it can also have a `line_pattern`. This is the line that the app adds to the log. In the
line, `{person}` is the position of the people, and `{value}` is the position of the answer. After you log the type, the app asks
for the people or the answer that the line has. If there is no `line_pattern`, the log shows the name of the type.

**A setup file cannot contain people.** The list of names stays on the device where you typed it. The app does not import a file
that has a `people` or `residents` key.

<!-- fields: observation_types -->

| Key | Necessary | Function | Permitted values |
|---|---|---|---|
| `id` | Required | The identifier of the type. | See the rules above. |
| `name` | Required | The text on the tile and in the shared log. | Text, a maximum of 200 characters. |
| `retired` | Optional | A retired type is a type that you do not use now. It has no tile on the board. | `true` or `false`. Without this key: `false`. |
| `board_position` | Optional | The position of the type on the board (11 tiles). | A whole number from 1 to 11. Two types that are not retired cannot have the same position. A retired type keeps its number, but it is not on the board. |
| `line_pattern` | Optional | The line that the app adds to the log, for example `Paired with {person}` or `Began task {value}`. | Text, a maximum of 500 characters, with `{person}` and `{value}` a maximum of one time each. To show a curly bracket in the log, write `{{` or `}}`. No other placeholder is permitted. |

## When the app refuses a file

The app reads the full file and shows all the errors, in the sequence of the file. It does not import a file that has errors. Each
message shows where the error is. This table has the types of message.

<!-- messages: the kinds of problem, by the code the app gives them -->

| Type | Cause | Solution |
|---|---|---|
| <!-- code:MALFORMED_JSON --> The file is not JSON | The app cannot read the file as JSON, or the file is larger than 1 MiB. The message gives the position. | Open the file in a text editor. Look at that position for a missing comma, quote or bracket. Make sure that it is the correct file. |
| <!-- code:WRONG_TYPE --> Incorrect type of value | The value has an incorrect type, for example text in the position of a number. | Use the type that the tables above give for that key. |
| <!-- code:MISSING_FIELD --> A required key is missing | The key is not in the file, or its value is `null`. | Add the key and its value. |
| <!-- code:UNKNOWN_FIELD --> A key that the app does not know | The spelling of the key is incorrect, or the key is from a different tool. | Remove the key, or correct the spelling. |
| <!-- code:UNSUPPORTED_VERSION --> A newer file | `schema_version` is higher than the app can read. | Update the app, then import the file again. |
| <!-- code:DUPLICATE --> Used two times | Two entries have the same id or name, or two types on the board have the same position. As an alternative, the `board` of a location has a type two times, or the `details` of an error type have a name two times. | Give each entry a different id, name or position. For a name or a position, you can also set one entry to retired. Use each type one time in a `board`, and each name one time in `details`. |
| <!-- code:OUT_OF_RANGE --> Out of limits | The value is blank, too long, too small or too large, or it is not one of the options. | Use a value that the tables above permit. |
| <!-- code:BAD_PATTERN --> An incorrect line | The `output_pattern` of a template, the `line_pattern` of an observation type or the `export_phrase` of an error type is incorrect. | See the next table. |
| <!-- code:BAD_ID --> Not an identifier | An `id` is not 8-4-4-4-12 hexadecimal digits, or is all zeros. As an alternative, the `board` of a location has the `id` of a type that is not in the file. | Make a new id. In a `board`, use the `id` of an error type in the file. |

For some of these errors, the app shows a different message, with the number of the entry in its list:

| Error | Cause | Solution |
|---|---|---|
| <!-- problem:OTHER --> Other errors | See the table above. | See the table above. |
| <!-- problem:EMPTY --> Missing or blank | A required value is missing or empty. | Add the value. |
| <!-- problem:TOO_LONG --> Too long | The text is longer than its limit. | Make the text shorter. The tables have the limits. |
| <!-- problem:NAME_TAKEN --> Name used two times | A different entry has the same name. | Change one name, or retire one entry. |
| <!-- problem:POSITION_TAKEN --> Position used two times | Two types that are not retired have the same board position. | Give each type a different position from 1 to 11. |
| <!-- problem:NO_PLACEHOLDER --> No answer in the line | The line of a template has no `{value}`. | Put `{value}` in the position of the answer, for example `Began task {value}`. |
| <!-- problem:STRAY_BRACE --> One curly bracket without its pair | A `{` or `}` does not have its pair. | To show a curly bracket in the log, write `{{` or `}}`. Make sure that each `{value}` has its two brackets. |
| <!-- problem:UNKNOWN_PLACEHOLDER --> An unknown placeholder | The line has a placeholder that the app does not know. | In a template, use only `{value}`. In an observation type, use only `{person}` and `{value}`. In an error type, use only `{unit}`. |
| <!-- problem:REPEATED_PLACEHOLDER --> A placeholder used two times | The line of an observation type has `{person}` or `{value}` more than one time, or the phrase of an error type has `{unit}` more than one time. | Use each a maximum of one time. |
| <!-- problem:PEOPLE_IN_FILE --> People in the file | The file has a `people` or `residents` key. A setup file cannot contain people. | Remove the key. Add people in the app. |

## Keeping the file out of the wrong hands

A real setup file contains your name and the names of your locations. Do not put it in a public location, and do not attach it to a
support request. The names in the [sample setup file]({{ site_url }}demo/demo-setup.ejconfig) are not real, and you can share it.

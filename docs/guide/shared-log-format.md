# The shared log format

This page explains the exact text of a shared log. It is for people who read the log with a tool. The
text is plain UTF-8 text, with one entry on each line. The names in the examples are not real.

The format does not change, so that a downstream tool can read it. The tests of the app compare each byte of its output with example
files.

## A whole log

```
Tester: Sam Example
Date: 7 Nov 2026
UNIT #: UNIT-27
Location: North Site
Software Version: v1.4.2

10:05 T| Wrong Response
10:20 T| Stopped Responding – caller said wait
10:30 Device restarted
11:02 T| Slow Response – asked about the schedule
13:15 Software Version changed: v1.4.2 → v1.5.0
13:40 T| Connection Lost

Totals: Wrong Response 1, Stopped Responding 1, Slow Response 1, Connection Lost 1
```

A log has three parts: the **header**, a blank line, and the **timeline**. If **Include a totals line** is on, the log also has a
blank line and the **totals** at the end.

- Lines end with a line feed (`\n`). There is no line feed after the last line.
- **Share log** and **Copy log** make the same text. **Copy** on one entry makes only the line of that entry.

## The header

The header has five lines, always in this sequence:

| Line | Contents |
|---|---|
| `Tester: <name>` | Your name from Settings |
| `Date: <day> <month> <year>` | The day of the log: `7 Nov 2026`. The month has three letters and is always in English |
| `<prefix> #: <unit>` | The unit prefix from Settings, then ` #:`, then the unit with its number and suffix: `UNIT #: UNIT-27-prod` |
| `Location: <location>` | The location that you selected in Today's details |
| `Software Version: <version>` | The version. If there is a commit, it is in parentheses: `v1.4.2 (a1b2c3d)` |

If a field is empty, the line has only the label and the colon: `Location:`.

If you added other versions in Today's details, each version has its own line after the header: `<name> Version: <version>`. For
example: `Influencer Version: v4.5.0`. If a version has no number, the line shows `not set`.

## The timeline

Each entry is one line: `<time> <text>`. The entries are in the sequence in which they occurred. Thus, if a log continues after
midnight, `23:50` is before `00:10`. The log does not show deleted entries.

### The time

The default is a 24-hour clock without seconds: `09:07`. You can change the format in Settings. All your logs use this format, also
past logs:

| Format | Example |
|---|---|
| 24-hour | `13:15` |
| 24-hour with seconds | `13:15:59` |
| 12-hour | `01:15 PM` |
| 12-hour with seconds | `01:15:59 PM` |

For a 12-hour clock, a setup file can also set lower-case `am` and `pm` (`meridiem`). The log shows each time in the time zone where
you logged the entry.

### An error line

An error line is `<time> <prefix> <error type>`. If the entry has a note, ` – <note>` follows (an en dash with a space on each side):

```
10:05 T| Wrong Response
10:20 T| Stopped Responding – caller said wait
```

- The default **prefix** is `T|`. You can change it in Settings, or with `error_prefix` in a setup file. It has a maximum of 12
  characters. If the prefix is empty, there is also no space after it: `10:05 Wrong Response`.
- The downstream ticket indexer reads this marker. Do not edit it in a log that you shared.
- If a note has more than one line, the log shows it on one line.
- If the error type has a [phrase](setup.md#a-phrase-in-the-log), the log shows the phrase in place of the name. The unit in the
  phrase is the unit at the time of the entry: `10:05 T| UNIT-27 gave a wrong response`.
- If you gave [details](logging.md#details-of-an-error), they are in parentheses after the error and before the note:
  `11:02 T| Wrong Response (Expected: task 1) – second try`. The log does not show a detail that you left empty.

### A note on its own

An entry with a note and no error has only the time and the words. It has no label and no prefix:

```
10:30 Device restarted
```

A note from a note template has the same format.

### A change to the header

If a header field changes during the day, the log shows the change (see
[Today's details](todays-details.md#when-the-software-version-changes)):

```
13:15 Software Version changed: v1.4.2 → v1.5.0
12:00 UNIT # changed: UNIT-28 → UNIT-31
```

The line has the label of the field, ` changed: `, the previous value, an arrow `→` and the new value. The entries before it keep
the previous value. The header shows the value from the start of the day. If the field was empty, the previous value is also empty:
`Location changed:  → Back Room Annex`.

### An observation

If the second board is on, an observation has its own line. The line has no error prefix, so the ticket indexer does not read it:

```
10:12 Paired with A.S.
10:40 Paired with A.S., J.P. and P.S.I.
11:10 Paired with someone
11:20 Paired with (person not set)
```

- There is no label after the time. An early version of the app could save a label. If your phone has one, the log shows it after the
  time, with a space on each side.
- **Names in shared logs** controls the name of a person: initials (the default), the full name, or `someone`. A person that you
  removed with Forget shows as `someone`. If a type asks for a person and you did not select one, the line shows
  `(person not set)`.
- If the observation has a note, the note follows after ` – `, the same as on an error line.
- The log does not contain the list of people.

## The totals line

If **Include a totals line** is on and the log has one or more errors, the log ends with a blank line and this line:

```
Totals: Wrong Response 3, Stopped Responding 1, Slow Response 2, Connection Lost 1
```

- This line shows the name of each error type, also if the type has a phrase.
- This line counts only errors. It does not count notes, header changes or observations.
- If the log has observations, a line for them follows: `Observations: Paired with 2, Began task 1`. If the log has no errors, it has
  only this line. It has the observation types in the sequence of their first use, but not the names of people.
- The error types on the board are first, in the sequence of the board. The other types follow, in the sequence of the full list. A
  type that is not in the list now is last.

## What this page does not promise

There is no agreement with a downstream tool about the text of the totals (`Totals: `, `Observations: `, a comma between types and a
space before each count). If your tool reads the totals, do a test with a real log first.

## See also

- [Sharing and the next day](sharing.md): how to share and copy a log.
- [The setup file](setup-file.md): `error_prefix`, `time_format`, `include_totals`.
- [Settings](settings.md): the settings that change the text.

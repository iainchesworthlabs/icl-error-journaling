# Quick reference

This page has the gestures, times and limits of Field Test. Each row has a link to the page that explains it.

## Gestures

| Gesture | Result | More |
|---|---|---|
| **Double-tap** a tile | The app logs that error with the time of the tap | [A day of logging](logging.md#log-an-error-double-tap) |
| **Tap** a tile one time | The app shows the hint "Double-tap to log". It does not log an error | [A day of logging](logging.md#log-an-error-double-tap) |
| **Hold** a tile for 0.5 seconds | The app logs the error with a note, as one entry | [A day of logging](logging.md#log-an-error-with-a-note-hold) |
| Double-tap the same tile again while the message shows | The app logs the error again. The message shows ×2, ×3 and so on | [A day of logging](logging.md#undo-and-repeats) |
| Tap **Undo** on the message | The app removes the entry fully | [A day of logging](logging.md#undo-and-repeats) |
| Tap **Other…** | A list opens for the errors that are not on the board, with a search field | [A day of logging](logging.md#other-errors-that-are-not-on-the-board) |
| Tap the **Last** bar | Review opens | [A day of logging](logging.md#the-last-bar) |
| Tap an entry in **Review** | You can change its error, time or note | [Sharing and the next day](sharing.md#review) |
| **Swipe an entry left** in Review | You can copy it or delete it | [Sharing and the next day](sharing.md#review) |
| **Hold and drag** a tile in the board layout | The tile moves | [Setting up the board](setup.md) |
| Swipe along the **Observations** strip | The app changes to the other board (only on the strip) | [Observations](observations.md) |

## Times

| Function | Time |
|---|---|
| Undo is available | For 5 seconds after you log |
| Hold a tile to log with a note | 0.5 seconds |
| Dictation stops | When you tap the microphone, after one minute of silence, when you go out of the app, or when you tap Add |

## Limits

| Item | Limit |
|---|---|
| Tiles on a board | 11, and the **Other…** tile |
| Error prefix | A maximum of 12 characters, on one line. It can be empty |
| Unit prefix | A maximum of 20 characters, without `-` or `#` |
| Details that an error type can ask for | A maximum of 2. Each name has a maximum of 40 characters, and each answer 200 |
| Phrase of an error type | A maximum of 500 characters, with the unit a maximum of one time |
| The name of a person | A maximum of 60 characters. Two people cannot have the same name |
| A setup file | A maximum of 1 MiB, and a maximum of 500 entries in each list |

[The setup file](setup-file.md#the-rules-for-the-whole-file) has all the limits of a setup file.

## What the shared log looks like

```
Tester: Sam Example
Date: 7 Nov 2026
UNIT #: UNIT-27
Location: North Site
Software Version: v1.4.2

10:05 T| Wrong Response
10:20 T| Stopped Responding – caller said wait
10:30 Device restarted
```

[The shared log format](shared-log-format.md) explains each line.

## Where to look

- If you have a problem: [Troubleshooting](troubleshooting.md).
- For the meaning of a word: [Glossary](glossary.md).
- For a setting: [Settings](settings.md).
- For what the app keeps, and where: [Where your data is kept](your-data.md).

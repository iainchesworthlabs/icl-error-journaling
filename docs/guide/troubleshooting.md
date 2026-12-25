# Troubleshooting

This page has the problems that can occur, their causes and their solutions. If your problem is not here, see
[Support](../support.md). Send the exact words of the message.

| You see | Go to |
|---|---|
| A red message: "The app did not save" an entry | [“The app did not save …”](#the-app-did-not-save) |
| A yellow message: "The app repaired your log" | [“The app repaired your log”](#the-app-repaired-your-log) |
| "The app cannot import this file" | [“The app cannot import this file”](#the-app-cannot-import-this-file) |
| "The app did not share the log" | [“The app did not share the log”](#the-app-did-not-share-the-log) |
| "The shortcut or widget asked for an error type that is not in Settings" | [The shortcut or widget](#the-shortcut-or-widget-asked-for-an-error-type) |
| An empty board, or a tile that is missing | [The board is empty](#the-board-is-empty), [A tile is missing](#a-tile-is-missing-from-the-board) |
| An incorrect time, or a problem with the new day prompt | [An entry has the wrong time](#an-entry-has-the-wrong-time), [The new day prompt](#the-new-day-prompt-did-not-appear-or-came-back) |
| A different setup after an import | [I replaced my setup by mistake](#i-replaced-my-setup-by-mistake) |

## "The app did not save …"

![A red message at the top of the Log screen: The app did not save Stopped Responding. The app did not add an entry to the log. Double-tap Stopped Responding to log it again.](img/write-failed.png){ width="270" }

**Cause:** the app could not write the entry, so it did not add the entry to the log. [Where your data is kept](your-data.md)
explains how the app saves entries.

**Solution:** double-tap the same tile again. If the message shows again, make sure that the phone has free storage. Then start the
app again. If the problem continues, send the words of the message to Support. The entries that you logged before the message are
safe.

## "The app repaired your log"

![A yellow message at the top of the Log screen: The app repaired your log. The app stopped incorrectly the last time. It made your log again from 7 saved records.](img/recovery.png){ width="270" }

**Cause:** the app stopped before it completed a task, for example because the phone had no battery power. When the app opened
again, it examined today's log and repaired it from the saved entries.

**Solution:** tap **Look at the log in Review** and make sure that the last entries are correct. Add the entries that are missing, and
correct the entries that are incorrect. Then close the message.

## "The app cannot import this file"

![The import errors screen: The app cannot import this file, with the list of problems found in the file.](img/import-errors.png){ width="270" }

**Cause:** the setup file has errors. The app did not change your setup.

**Solution:** the messages are in the sequence of the file, and each message shows where the error is. Correct the errors in the file,
then tap **Choose another file**. [The setup file](setup-file.md#when-the-app-refuses-a-file) explains all the messages. If you got
the file from a different person, send the list to that person.

## "The app did not share the log"

**Cause:** the share was not completed. The log did not change, and it stays as **Not shared**.

**Solution:** try again. As an alternative, tap **Copy log** at the top of Review and paste the log into a message. Copy log does not
identify the log as shared.

## The shortcut or widget asked for an error type

**Cause:** the shortcut or the widget uses an error type that you retired, or a name that changed. The app did not log an error.

**Solution:** edit the shortcut or the widget. For a widget, type the name as it is in **Settings**, **Error types**. See
[Log from outside the app](logging.md#log-from-outside-the-app).

## The board is empty

There are no error types. Tap **Add error types**, or import a setup file. See [Setting up the board](setup.md).

## A tile is missing from the board

The board has a maximum of 11 error types. A type is not on the board if you retired it, or if it is after the 11th type in the
**Error types** list. The types after the 11th are in **Other…**. If the location in Today's details has
[its own board](setup.md#a-board-for-one-location), its tiles can be different.

To put a type on the board, open **Settings**, tap the tile that you want to replace, and select the type. See
[Setting up the board](setup.md#your-board).

## An entry has the wrong time

Open **Review**, tap the entry and change **Time**, then tap **Save**.

## The new day prompt did not appear, or came back

The app shows the prompt the first time that you open it on a date after the date of the open log. If you select **Keep … log open**,
the log stays open and you continue in it. To start a new log at a different time, open Today's details and tap **Start a log for a
different unit or site**.

## I replaced my setup by mistake

An import replaces the board, locations, templates and preferences. You cannot undo it. Your logs do not change. If you have the
previous setup file, import it again.

!!! tip "Export your setup before you import a new file"
    Open **Settings**, **Import or export**, and export your setup first. Then you can import it again if necessary.

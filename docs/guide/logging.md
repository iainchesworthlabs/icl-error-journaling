# A day of logging

You use the Log screen during the day. From the top, it has **Today's details**, the note chips and the note field, the
**Last** bar, and the board.

![The Log screen: the purple Today's details card, note chips, the note field with an Add button, the Last bar and the tiles.](img/log-board.png){ width="270" }

| Task | Procedure |
|---|---|
| Log an error | **Double-tap** its tile |
| Log an error with a note | **Hold** its tile for 0.5 seconds |
| Remove the last entry | Tap **Undo** in less than five seconds |
| Log an error that is not on the board | Tap **Other…** |
| Log a note without an error | Type it and tap **Add** |

The [Quick reference](quick-reference.md) has these procedures with the times and the limits.

## Log an error: double-tap

**Double-tap** a tile to log that error with the time of the tap. The tile shows how many of these errors you logged today,
and a message shows at the bottom.

One tap does not log an error. It only shows the hint **Double-tap to log**. Thus, an accidental touch does not make an entry.

![The Log screen after a single tap on a tile, with the hint Double-tap to log at the bottom.](img/log-tap-hint.png){ width="270" }

## Undo and repeats

For five seconds after you log an error, the message has an **Undo** button. This button removes the entry fully.

If the same error occurs again while the message shows, double-tap the tile again. The message changes to **×2**, **×3** and so
on.

When the message does not show, change or delete an entry in [Review](sharing.md#review).

## Log an error with a note: hold

**Hold** a tile for 0.5 seconds to log the error with a note, as one entry.

- **If you typed a note but did not tap Add:** the app logs the error with that note and clears the field. If you tap **Undo**,
  the app removes the entry and puts the note back in the field.
- **If the note field is empty:** the app logs the error and opens **Edit entry** with the cursor in the note. **Save** adds the
  note. **Cancel** keeps the entry without a note.

![The Edit entry sheet after holding a tile: the error, the time, an empty Note field and a preview of the line in the shared log.](img/log-hold-note.png){ width="270" }

## Other: errors that are not on the board

Tap the last tile, **Other…**, one time to open it. It shows all the error types and a search field, with **Add a new error
type** at the top. Select a type to log it.

![The Log another error sheet with the search field filled in and the matching error types listed.](img/log-other-search.png){ width="270" }

## Notes

To log a note without an error, type in the note field and tap **Add**. The time of the note is the time when you tap **Add**.

- To start a new line, tap Return. A note can have more than one line. While you type, the field becomes larger, to a maximum
  of five lines, and then it scrolls. When you go out of the field, it shows one line again. The shared text shows each note on
  one line.
- If you start a note and do not add it, the app keeps the text when you go out of the app.

### Dictating a note

If your phone can recognise speech on the phone, the note field has a microphone at its right end. In a right-to-left language,
the microphone is at the left end. Tap the microphone and speak. The field shows your words. To stop, tap the microphone again.

- Dictation also stops after one minute of silence, when you go out of the app, or when you tap **Add**. The note is the text
  that is in the field at that time.
- The app does not listen until you tap the microphone. The first time, the phone asks you to allow the microphone and speech
  recognition. If you do not allow them, the app shows a message, and you can continue to type notes.
- The phone recognises the words. The app does not send sound or text. You can edit the words.
- If the phone cannot recognise speech in your language on the phone, the app does not show the microphone.

### Note templates

**Note templates** are the chips above the field. Tap a chip, answer its question and tap **Add**. The app adds the line to the
log. The sheet shows the line before you add it.

![The Began task sheet with the answer 1 typed and the line in the log below it.](img/log-template-value.png){ width="270" }

## The Last bar

The **Last** bar shows the latest entry and the number of entries for today. Tap it to open Review.

## The Observations board (optional)

If the second board is on (see [Setup](setup.md#the-second-board-observations-optional)), the **Observations** tab shows a board
for the work that you did. [Observations](observations.md) explains how the two boards are different. **Double-tap** a tile to
log an observation. The count, the undo message and the hold gesture are the same as on the Errors board. The **Other** tile
shows the observation types that are not on the board.

The app does not contain observation types. The board shows only the types that you make in **Settings**, **Observation types**,
or the types from a [setup file](setup-file.md). Until there is a type, the board is empty and its tiles show **Add observation
type**.

### The entry is logged first, and the question comes second

If the line of the type has a person, for example “Paired with [person]”, the **People** list opens immediately:

- The people that you used last are chips below the heading **Recent**. Tap a chip to select that person. The people at the
  current location are first in the list.
- Type a name in the search field. If there is no match, tap **Add "name" as a new person**. Subsequently, you can select the
  name from the list. If two names are different only in capital letters or spaces, they are the same person.
- Tap a name to select it, and tap it again to clear it. You can select a maximum of 20 people. **Everyone here** selects the
  people at the current location.
- Tap **Done** to add the people to the entry. **Skip** does not change the entry, and it shows as “person not set”.

If the line of the type has an answer, a small sheet asks for it. **Cancel** does not change the entry.

!!! tip "The app keeps the entry if you stop"
    The app saves the entry before the sheet opens. Thus, the entry stays when you close the sheet or go out of the app.
    **Undo** removes the entry and closes the sheet. Names stay on the phone. They are not in the setup file, and by default the
    shared text shows them as initials.

Next: [Today's details](todays-details.md).

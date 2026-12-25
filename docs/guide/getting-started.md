# Getting started

Field Test is an error log for software and hardware test sessions. Double-tap a tile when an error occurs, and add a short
note if necessary. At the end of the day, share one plain text log.

!!! note "Summary"
    - The app is for iPhone, iPad, Mac, Windows and Linux. [Downloads](../downloads.md) tells you how to install it. For the mouse
      and the keys, see [Field Test on a computer](computer.md).
    - **Double-tap** a tile to log an error with the time. One tap only shows a hint.
    - Your data stays on your device until you share the log ([Privacy](../privacy.md)).
    - You can log errors before you enter the details.

<!-- When Android ships, say: Install Field Test from the store of your device. It is for iPhone and iPad, and for Android phones and tablets. -->

## The first time you open it

The first screen asks you how to start.

![The first screen: the app name, a Set up by hand button and an Import a setup file button.](img/first-launch.png){ width="270" }

### If you have a setup file

Tap **Import a setup file**. A setup file contains the error types, the locations and the note templates of your team. Thus,
your board is ready immediately. The app shows the contents of the file and asks you to confirm before it changes your setup.
See [Importing and exporting](setup.md#importing-and-exporting-a-setup-file).

### If you do not have a setup file

Tap **Set up by hand**. The app asks for two values. They are in the header of each log that you share:

| Field | What to enter |
|---|---|
| **Tester** | Your name. |
| **Unit prefix** | The letters before the number of a unit, for example `UNIT`. Each day, you type only the number. |

![The About you screen, with Tester and Unit prefix filled in and a Continue button.](img/first-launch-by-hand.png){ width="270" }

Tap **Continue**. The Log screen opens with an empty board and an **Add error types** button. Add the types that you log.
Each type becomes a tile. [Setting up the board](setup.md) tells you how.

![The Log screen without error types: a card that says Your board is empty and has an Add error types button.](img/log-empty-board.png){ width="270" }

## Your first entry

1. Tap the purple card at the top and enter **Today's details**: the unit number, the location and the software version.
   You can also do this after you log errors. The card shows which fields are empty.
   [Today's details](todays-details.md) explains each field.
2. **Double-tap** a tile. A message shows the error and the time, and the count on the tile increases.
3. If you used the incorrect tile, tap **Undo** on the message in less than five seconds.

![The Log screen with a board of tiles, the count on each tile and a message that says Stopped Responding logged at 10:20 with an Undo button.](img/log-board.png){ width="270" }

At the end of the day, open **Review** and tap **Share log**. [Sharing and the next day](sharing.md) explains this step.

## Where to go next

- **Your day:** [A day of logging](logging.md), and the [Quick reference](quick-reference.md) for gestures and times.
- **The setup of your team:** [Setting up the board](setup.md). If you prepare the setup for other people, see
  [Rolling out to a team](rolling-out.md).
- **If you have a problem:** [Troubleshooting](troubleshooting.md).

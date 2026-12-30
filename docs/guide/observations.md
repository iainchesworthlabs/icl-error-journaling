# Observations

Observations is the second board. Use it for the work that you did near the unit. For example, log the
person that you paired with, the task that you started, or the room that you entered. It is **on** in
a new installation of version 1.3 or later.

![The Observations board: a strip with its name and six tiles, with a count on each tile that has observations.](img/observations-board.png){ width="270" }

This page is a summary. The other pages have the procedures.

## How it differs from the Errors board

| | Errors board | Observations board |
|---|---|---|
| What it logs | The errors that occurred | The work that you did, or what you saw |
| Tile types | Error types | Observation types, which you make |
| After a double-tap | The app logs the error immediately | The app logs the observation immediately. If the line of the type has a person or an answer, the app then asks for it |
| Line in the shared log | `10:05 T| Wrong Response` | `10:12 Paired with A.S.` |
| The ticket indexer reads it | Yes, by the `T|` marker | No. The line has no `T|` |
| In the totals | On the **Totals** line | On a different line, **Observations** |

The header card, the note field and the **Last** bar are the same on the two boards. Thus, there is only one draft of a note,
and **Last** shows the latest entry from the two boards.

## Turn it off or on

If you do not use the board, set **Second board: Observations** to off in **Settings**. The app then hides the board and its
tab, and the name of the first tab becomes **Log**. It does not delete the entries. They stay in the log, in Review and in
History. [Setting up the board](setup.md#the-second-board-observations-optional) has the procedure.

In versions before 1.3, the board was off until you set it to on. An update does not change this setting. Thus, if you do not
see the **Observations** tab after an update, set **Second board: Observations** to on.

The app does not contain observation types. The board is empty until you make a type or import a setup file that has types.

## Observation types and their lines

Each type has a name. It can also have a **line in the log**:

- If the line has `[person]`, the app asks for the person after you double-tap. “Paired with [person]” becomes “Paired with
  Alex Sample”.
- If the line has `[answer]`, the app asks for a short answer. “Began task [answer]” becomes “Began task 1”.
- If the line has none of these, the app does not show a question. If there is no line, the log shows the name of the type.

[Setting up the Observations board](setup.md#setting-up-the-observations-board) explains the editor. A setup file can also
contain observation types, as `observation_types` ([The setup file](setup-file.md#observation-types)).

## People

The list of people is optional, and it stays on the phone. It is not in a setup file, and the app does not add names to it.
[People](setup.md#people) on the setup page tells you how to add, rename, retire and forget a person.

**Names in shared logs** controls how a shared log shows a person:

| Setting | Text in the log |
|---|---|
| Initials (the default) | `A.S.` |
| Full name | `Alex Sample` |
| Someone | `someone` |

**Review** and the **Observations** board always show the full name, because they stay on the phone. A person that you forgot
with **Forget** shows as “someone”. If a type asks for a person and you did not select one, the line shows “(person not set)”.

## Review and sharing

An observation has its own line in [Review](sharing.md#observations-in-review). Tap it to change the observation, the
people, the answer, the time or the note. [The shared log format](shared-log-format.md#an-observation) explains the shared
text of an observation.

## What it does not do

Observations does not keep a list of people outside the phone. It does not change the lines that the ticket indexer reads. If
a log has no observations, its text is the same as when the board is off.

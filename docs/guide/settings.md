# Settings

This page explains each setting and its default. The groups on this page can be different from the groups on the screen.

## Who you are

| Setting | Function | Default |
|---|---|---|
| **Tester** | Your name, at the top of each log that you share | You enter it the first time that you open the app |
| **Unit prefix** | The letters before the number of a unit, for example `UNIT`. You type the number in Today's details | You enter it the first time that you open the app |
| **Number suffixes** | The options that you can add after a unit number, for example `prod` and `dev`. The first option is always **None** | `prod` and `dev` |

[Today's details](todays-details.md) shows how these three become `UNIT-27-prod`.

## What you log

| Setting | Function | More |
|---|---|---|
| **Error types** | All the errors that you can log. The first 11 are on the board. The other types are in **Other…** | [Setting up the board](setup.md#error-types) |
| **Board for** | The locations that use the board that you see: all locations, or one | [Setting up the board](setup.md#a-board-for-one-location) |
| **Your board** | The type of each tile | [Setting up the board](setup.md#your-board) |
| **Locations** | The options for Location in Today's details | [Setting up the board](setup.md#locations-and-number-suffixes) |
| **Note templates** | The chips above the note field. Each chip asks a question and adds a line to the log | [Setting up the board](setup.md#note-templates) |

When you **retire** a type, the app removes it from the board and from **Other…**. The type stays on the entries that you logged
before.

## What the shared log says

| Setting | Function | Default |
|---|---|---|
| **Include a totals line** | Adds the count of each error type and each observation type at the end of a shared log | Off |
| **Time format** | 24-hour or 12-hour, with or without seconds. All your logs use this format, also past logs | 24-hour, no seconds |
| **Error prefix** | The marker before each error. Change it only if the tool that reads your log uses a different marker. **Reset to T\|** sets it to the default | `T\|` |
| **Names in shared logs** | How a shared log or a CSV file shows the name of a person: Initials, Full name or Someone | Initials |

[The shared log format](shared-log-format.md) shows how these settings change the text.

## The second board

| Setting | Function | Default |
|---|---|---|
| **Second board: Observations** | Shows the Observations board and its tab | On in a new installation. An update does not change it |
| **Observation types** | The tiles of that board, and the line for each tile | None. The app does not contain observation types |
| **People** | The names for an observation | Empty |

[Observations](observations.md) has a summary.

## Setup files

**Import or export** moves your setup to a different phone, or gets it back from a file. An import replaces your setup, but your
logs do not change. [Rolling out to a team](rolling-out.md) tells you how to send a setup to other people.

## Help and about

- **Quick help** has short answers that you can read without a connection. Each topic has a link to this guide.
- **User guide**, **Support** and **Privacy** open pages of this site in your browser. The browser makes the connection. The app
  does not.
- **About Field Test** shows the version of the app. The commit is in the **This build** group. When you report a problem, send
  these two values to Support. Tap **Version** to see the changes in each version. After an update, the app also shows these
  changes one time. The page also has the open-source components with their licences, and a link to the source code.
- **Developer** is a page for the people who develop the app. It is on the About page of a TestFlight version, and has the switch
  for the [profiler](../privacy.md#profiling).

## What is not a setting

- There is no account, and you do not sign in.
- There are no settings for cloud sync or backup, because the app does not have these functions.
- The time of an entry comes from the clock of the phone. You can change the time of an entry in [Review](sharing.md#review).

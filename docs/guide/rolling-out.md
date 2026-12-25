# Rolling out to a team

This page is for the person who sets up Field Test for other people. Then all the people in the team start with the same board,
locations, notes and settings.

## The idea

You set up one phone, export a **setup file**, and send the file to the other people. Each person imports it. A setup file
contains the board, the locations, the note templates and the settings. It does not contain logs or people.

Version 1.0 of the app does not accept a file that has a phrase, details or a board for one location. If your file has one of
these, make sure that each person has version 1.1 before you send it.

## Prepare the file

1. On one phone, set up the error types, locations, note templates, unit prefix, time format, error prefix and totals line.
   [Setting up the board](setup.md) has the procedures.
2. The file must contain the name of the tester and the unit prefix. Each phone that imports the file shows that name until the
   user changes it in **Settings**. Thus, use a general name in the file, or tell the users to change it.
3. In **Settings**, **Import or export**, tap **Export this setup…**. Then save or send the file.

You can also write the file by hand or change it with a script. [The setup file](setup-file.md) explains all the keys. The app
does not accept a key that it does not know. Thus, it finds spelling errors.

## Check it before you send it

1. Import the file on a second phone. The app shows the contents of the file and asks you to confirm.
2. If the file has errors, the app does not change the setup. Each message shows where the error is in the file
   ([When the app refuses a file](setup-file.md#when-the-app-refuses-a-file)).
3. Share a log from that phone and read the text. Make sure that the error prefix, the times and the totals line are correct for
   the tool that reads the log ([The shared log format](shared-log-format.md)).

## Send it

Send the file with a chat app, Mail, AirDrop or a shared folder. The extension of a setup file is `.ejconfig`. When a user opens
the file on a phone, Field Test asks to import it.

Do not put a real setup file in a public location, and do not attach it to a support request. It contains the names of your
locations and units. The names in the [sample setup file]({{ site_url }}demo/demo-setup.ejconfig) are not real, and you can share
it. [Keeping the file out of the wrong hands](setup-file.md#keeping-the-file-out-of-the-wrong-hands) has more data.

## What import changes, and what it keeps

| Changes | Does not change |
|---|---|
| The board, locations, note templates and preferences (with the name and the unit prefix) | All the logs |
| The observation types, if the file has them | The people list |

An import **replaces** the setup on that phone. The app asks you to confirm first. If a person replaces a setup by accident, see
[Troubleshooting](troubleshooting.md#i-replaced-my-setup-by-mistake).

## Update the team

Change the file, export it again, and send the new file. Each person imports it. Do not change the `id` of an entry. The app
keeps the id of an entry when you export and import it. If you change an id, the app adds a new entry.

## Check that a phone has it

On the phone, open **Settings** and look at the board and the lists. The **About** page shows the version of the app. The commit
is in the **This build** group.

## Limits to remember

A setup file has a maximum of 1 MiB, and each list has a maximum of 500 entries. The board has 11 tiles and the **Other…** tile.
[The setup file](setup-file.md#the-rules-for-the-whole-file) has all the limits.

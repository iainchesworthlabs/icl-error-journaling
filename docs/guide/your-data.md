# Where your data is kept

This page tells you what Field Test keeps on your phone, how it protects your entries, and what occurs when the app stops
incorrectly. For the data that goes out of the phone, read [Privacy](../privacy.md).

## What is on the phone

All the data is in the storage that the system gives to the app, on your phone or tablet. Other apps cannot read it. The app
keeps:

- **Your logs**: the entries and the details of each day.
- **Your setup**: the error types, locations, note templates, observation types and preferences.
- **The people list**, if you use Observations. It is in a different file.
- **A note that you started and did not add**, so that you can continue it.

The files use the data protection of the system. After the phone starts again, the files stay locked until you unlock the phone
for the first time. A log goes out of the phone only when you share it, copy it or export it as a CSV file.

On iPhone and iPad, the app also gives the names of your error types to the system. The Shortcuts app and Siri use them to show
you a list. The app does not give your logs to the system.

## How an entry is saved

The app keeps each log in two forms: a database and a **journal**. A journal is a file of records, and the app only adds records
to it. When you double-tap a tile, the app writes the record of the entry to the journal. It makes sure that the record is in the
storage of the phone **before** it writes the entry to the database. The app shows the entry as logged only after these two steps
are complete.

Thus, the app does not show an entry as logged before it is saved. If the app cannot write the entry, it shows the message
[“The app did not save …”](troubleshooting.md#the-app-did-not-save). Then you double-tap the tile again.

## When the app did not close properly

If the phone has no battery power, or if the app stops while it writes, the database and the journal can be different. Each time
that the app starts, it compares them before it shows the board:

| What the app finds | What the app does | What you see |
|---|---|---|
| No problem | No change | No message |
| The journal has records that are not in the database | Adds the records to the database | Possibly [“The app repaired your log”](troubleshooting.md#the-app-repaired-your-log) |
| The database is damaged or missing | Makes a new database from the journals, and puts the damaged files in a quarantine folder | “The app repaired your log” |
| The last record of a journal is not complete | Removes that record | No message, or “The app repaired your log” |
| Some records are damaged | Makes the log again from the good records | A message with the number of records that the app could not read |
| The app cannot repair the open log | Starts a new, empty log | A message that tells you this |

The app puts the files that it replaces in a folder with the name `quarantine` in its storage. It keeps the newest five quarantine
folders and removes the older ones. The folders stay on the phone, and the app does not send them.

After a repair, open **Review** and make sure that the last entries are correct. The app can get back only the entries that it
saved.

## Deleting

- **The log of one day:** delete it in History. You cannot get a deleted log back.
- **All the data:** delete the app. This also deletes its logs, its setup and its settings.

## Backups

If the backup of the phone is on, it includes all the files of the app. The backup is in your account, and the developer cannot see
it. A copy in a backup stays there until you replace or delete the backup. See [Privacy](../privacy.md#your-device-backup).

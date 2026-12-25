# Glossary

This page explains the words that Field Test uses, in alphabetical sequence.

**Attached note**
: A note on the same line as an error, after a dash. To add one, hold a tile. You can type the note first.
  See [A day of logging](logging.md#log-an-error-with-a-note-hold).

**Board**
: The grid of tiles on the Log screen. It has a maximum of 11 tiles that you select, and the **Other…** tile.
  See [Setting up the board](setup.md#your-board).

**Commit**
: The short code (7 to 12 letters and numbers) that identifies the build of the software that you test. It is optional.
  See [Today's details](todays-details.md#the-fields).

**CSV file**
: A file with the entries of several days, for a spreadsheet. See [History](history.md#export-as-csv).

**Details**
: One or two answers that an error type asks for after you log it, for example Expected and Actual.
  See [A day of logging](logging.md#details-of-an-error).

**Double-tap**
: Two quick taps on a tile. This logs the error. One tap only shows a hint.

**Error prefix**
: The marker before the name of the error on each error line of a shared log. The default is `T|`. The ticket indexer reads it.
  See [The shared log format](shared-log-format.md#an-error-line).

**Error type**
: A type of error that you log, for example Wrong Response. Each type has a name and a colour. It is a tile on the board, or it is
  in **Other…**. See [Setting up the board](setup.md#error-types).

**Facilitator**
: The name of the tester field in a setup file. In the app, this field is **Tester**.

**History**
: The list of your past logs. See [History](history.md).

**Journal**
: A file of records, adjacent to the database. The app only adds records to it. The app uses the journal to repair a log.
  See [Where your data is kept](your-data.md#how-an-entry-is-saved).

**Location**
: The site in the header of a log. You make a list of locations in Settings and select one in Today's details.

**Marker**
: The text after the time that identifies an error line. The default is `T|`, and you can change it in Settings. Notes and
  observations do not have a marker.

**Note template**
: A chip above the note field. It asks a question and adds a line to the log.
  See [Setting up the board](setup.md#note-templates).

**Number suffix**
: A word after the unit number, for example `prod` in `UNIT-27-prod`. In a setup file, the suffixes are environments
  (`unit_environments`).

**Observation**
: An entry on the second board, for work that you did or for something that you saw.
  See [Observations](observations.md).

**Other…**
: The last tile. It shows all the error types and a search field. You can also add a new type there.

**Phrase**
: The words that the log shows in place of the name of an error type. See [Setting up the board](setup.md#a-phrase-in-the-log).

**Quarantine**
: The folder for the files that the app replaces when it repairs a log.
  See [Where your data is kept](your-data.md#when-the-app-did-not-close-properly).

**Retire**
: To remove an error type, an observation type or a person from the lists. The entries that have it do not change.

**Review**
: Today's log, with the same words that you share. You can change, copy or delete an entry there.
  See [Sharing and the next day](sharing.md#review).

**Setup file**
: A text file (`.ejconfig`) that contains the board, locations, note templates and preferences. It does not contain logs or people.
  See [The setup file](setup-file.md).

**Shared log**
: The plain text that the app makes when you share or copy a log. See [The shared log format](shared-log-format.md).

**Tester**
: Your name in the header of a log. You enter it the first time that you open the app, and you can change it in Settings.

**Tile**
: One button on a board.

**Today's details**
: The header of the day's log: tester, date, unit, location and software version.
  See [Today's details](todays-details.md).

**Totals line**
: An optional line at the end of a shared log with the count of each error type. If the log has observations, a second line has the
  count of each observation type.

**Undo**
: A button on the message that shows for five seconds after you log. It removes the entry fully.

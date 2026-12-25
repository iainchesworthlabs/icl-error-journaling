# History

**History** shows your past logs, with the newest log first. Each row has the unit, the location, the number of entries and
the software version. It also shows if you shared the log. Today's log is on the Review tab.

![History: the rows Error counts and Export as CSV, then the logs grouped by date. Each row shows the unit and location, the number of entries and Shared with a time, or Not shared.](img/history.png){ width="270" }

| Task | Procedure |
|---|---|
| Read a past log | Tap it. |
| Share a past log again | Open it and tap **Share log again**. As an alternative, swipe it left in the list and tap **Share**. |
| Delete a past log | Swipe it left and tap **Delete**. |
| Count the errors of several days | Tap [**Error counts**](#error-counts). |
| Get the entries of several days in one file | Tap [**Export as CSV**](#export-as-csv). |

## Open a past log

Tap a log to read it. It has the same words as the shared log. An observation shows the full name of a person here. When you
share the log again, the text shows names as you set them in Settings.

You can edit an entry, copy the log, or tap **Share log again**. If you change a log after you share it, the app shows
**Changed since sharing** until you share the log again.

![A past log: its date, the number of entries, when it was shared, the header and the entries, with a Share log again button.](img/past-log.png){ width="270" }

## Share or delete from the list

Swipe a log left in History to show **Share** and **Delete**.

!!! warning "You cannot undo Delete"
    **Delete** asks you to confirm. The app removes a deleted log from this phone. You cannot get it back.

![The Delete this log question: the date, the location and the number of entries, and that you cannot get it back, with Delete log and Cancel.](img/delete-log.png){ width="270" }

## Error counts

**Error counts** shows the number of errors of each type. Select **7 days**, **30 days** or **All**. The type with the most errors
is first, and today's log is included.

The app does not count notes, observations or deleted entries. If a type has no errors on these days, it is not in the list.

![Error counts: the options 7 days, 30 days and All, the total number of errors, and the number for each error type.](img/error-counts.png){ width="270" }

## Export as CSV

**Export as CSV** makes one file with the entries of several days. A spreadsheet can open the file.

1. Select **7 days**, **30 days** or **All**. To use other dates, tap **From** and **To**.
2. Tap **Share CSV file** and select where the file goes.

![Export as CSV: the options for the days, the From and To dates, the number of logs and entries, and a Share CSV file button.](img/csv-export.png){ width="270" }

The file has one row for each entry, with these columns:

| Column | Contents |
|---|---|
| Date | The date of the entry, for example `2026-11-07` |
| Time | The time, on a 24-hour clock with seconds |
| UTC offset | The time zone of the entry, for example `UTC+11:00` |
| Kind | `Error`, `Observation`, `Note` or `Change` |
| Type | The name of the error type or the observation type |
| Text | The words of the line in the log |
| Note | The note on the entry |
| Unit | The unit prefix and the number |
| Environment | The number suffix, for example `prod` |
| Location | The location |
| Software version | The version, with its commit if there is one |

- If Observations is on, **Names of people** shows how the file writes a name. It is the same setting as
  [Names in shared logs](sharing.md#names-in-a-shared-log).
- If a cell starts with `=`, `+`, `-` or `@`, the app puts an apostrophe before it. Thus, a spreadsheet does not use it as a formula.
- An export does not identify a log as shared.

## What is kept

Past logs stay on the phone until you delete them. The app does not send them ([Privacy](../privacy.md)). When you import a
new setup, past logs do not change. [Where your data is kept](your-data.md) explains how the app stores and repairs a log.

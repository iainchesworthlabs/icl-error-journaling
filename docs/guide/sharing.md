# Sharing and the next day

At the end of the day, read the log in **Review** and share it. On the next day, the app asks you to start a new log.

## Review

The **Review** tab shows today's log with the same words that you share. It shows the header and all the entries in the
sequence of their times. There is one difference: Review always shows the full name of a person. A shared log shows names as you
set them in Settings (see below).

![Review: the log header and the entries, one per line with its time, and a Share log button.](img/review.png){ width="270" }

| Task | Procedure |
|---|---|
| Edit an entry | Tap it. Change the error, the time or the note, then tap **Save**. If you tap **Cancel**, the entry does not change. |
| Copy or delete an entry | Swipe it left to show **Copy** and **Delete**. |
| Copy the full log | Tap **Copy log** at the top. |
| Share the log | Tap **Share log**. |

![The Edit entry sheet: the error, the time, the note, and a Delete entry button.](img/edit-entry.png){ width="270" }

### Filter the entries

Use **Filter**, below the header, to show only some entries. The filter does not change the log.

- **Types of entry:** tap **Errors**, **Notes**, **Observations** or **Changes** to show only those entries. You can select more
  than one. To clear a selection, tap it again. **Observations** shows if the second board is on or if the log has observations.
- **Words:** type in the field. The app shows the entries that contain all the words. Capital letters, accents and extra spaces
  are not important, so `cafe` finds `Café`. The filter does not examine the time of an entry.
- **The two filters together** show only the entries that agree with both. Tap **Clear** to show all the entries again. The
  Filter row shows the number of entries, for example `Filter · 4 of 27`.

The filter changes only the entries that Review shows. **Copy log**, **Share log** and **Share log again** always use the full
log, and the number at the top is for the full log. You can tap, swipe, copy and delete the entries that you see. The app does
not save the filter. It clears the filter when you go out of the log, start a new log or close the app. A past log in
[History](history.md) has the same filter.

### Observations in Review

If you use the second board, each observation has its own line, for example `Paired with Alex Sample`.

![Review with an error and four observations; one reads Paired with (person not set).](img/review-observations.png){ width="270" }

Review always shows the full name. **Copy log** and **Share log** show names as you set them in Settings (the default is
initials). A person that you removed with Forget shows as **someone**. If an observation asks for a person and has none, it shows
**(person not set)**.

Tap an observation to open **Edit entry**. You can change the observation, the people, the answer, the time and the note.

- **People** opens the same picker as the board. You can select or clear people, find a name, add a new person, or select
  **Everyone here**. Retired and forgotten people stay on the entry until you clear them.
- **Save** keeps the change. **Cancel** does not change the entry.
- If you tapped **Skip** when you logged the observation, you can add the people here.
- Swipe, Copy, Delete and Undo operate the same as for an error.

![The Edit entry sheet of an observation: the observation, People showing (person not set), the time and the note.](img/edit-observation.png){ width="270" }

## Share the log

At the end of the day, tap **Share log**. The share sheet opens with the log as plain text.

The log has a header (tester, date, unit, location, software version) and one line for each entry:

```
10:20 T| Stopped Responding
11:02 T| Incorrect Action – asked for task 2
```

An error line has the time, the error prefix `T|`, the error type, and then a dash and the note. A note without an error has only
the time and the words. It has no prefix.

!!! warning "Do not edit the lines after you share"
    The downstream ticket indexer reads the `T|` marker. If your tool reads a different marker, change the prefix in Settings.
    [The shared log format](shared-log-format.md) explains each line.

If you use the second board, an observation has its own line without `T|`. The ticket indexer does not read it:

```
10:12 Paired with A.S.
10:31 Began task 1
```

### Names in a shared log

In Settings, you select how a shared or copied log shows the name of a person:

| Setting | Text in the log |
|---|---|
| **Initials** (the default) | `A.S.` |
| **Full name** | `Alex Sample` |
| **Someone** | `someone` |

**Share log**, **Copy** and **Copy log** all use this setting. It also applies when you share a past log again. Review and the
board always show the full name, because they stay on your phone. The app does not export the list of people. The totals have the
number of observations of each type, but not the names of people.

### Share and copy

Only **Share log** identifies a log as shared. **Copy log** does not.

## The next day

The first time that you open the app on a later date, it asks you to start a new log.

![The new day prompt: It's Sunday 8 November, Saturday's log has 7 entries and you did not share it, with Start a new log, Share Saturday's log first and Keep Saturday's log open.](img/new-day.png){ width="270" }

- **Start a new log.** Today's log is empty, and yesterday's log stays in History.
- **Share Saturday's log first.** The app shows this if you did not share the previous log, or if you changed it after you shared
  it.
- **Keep Saturday's log open.** You continue in the same log. Use this if a session continues after midnight.

When you start a new log, the app does not delete the previous log. It stays in History until you delete it.

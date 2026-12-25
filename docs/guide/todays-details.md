# Today's details

The purple card at the top of the Log screen shows the unit, the location, the software version, the date and your name. Tap
it to open **Today's details**. These fields are the header of the log that you share.

![Today's details: Tester, Date, Unit number, Number suffix, Location, Software version and Other versions, and a Start logging button.](img/todays-details.png){ width="270" }

You can log errors when some fields are empty. The card shows **These fields are empty** and the names of the fields.

## The fields

| Field | What to enter |
|---|---|
| **Tester** | The app enters this. To change the name, use Settings. |
| **Date** | The app enters this. |
| **Unit number** | Type only the number. The app adds the prefix from Settings. For example, `27` shows as `UNIT-27`. |
| **Number suffix** | Tap to select a word that goes after the number, for example `prod` or `dev`. Then `27` shows as `UNIT-27-prod`. The first option is **None**. The other options come from **Number suffixes** in Settings. The app saves the suffix with the unit number. |
| **Location** | Select a location from your list. As an alternative, select **Other…** and type the location. |
| **Software version** | The version of the software that you test. Type only numbers and dots, for example `1.4.2`. The field shows the **v**, and the log shows `v1.4.2`. If you type a v, the app does not add a second one. |
| **Commit** | The short code (7 to 12 letters and numbers) that identifies the build. If you do not know the code, keep this field empty. |
| **Other versions** | Other software that is important for the log. See below. |

![The Number suffix sheet: None, prod and dev.](img/environment.png){ width="270" }

### Other versions

Use **Other versions** for other software that is important for the log, for example a phone app. The row shows a summary, for
example `Influencer v4.5.0`, or **None**.

1. Tap the row to open a sheet, then tap **Add a version**.
2. Type a name and the version number, then tap **Done**.
3. To remove a version, tap **Remove this version**.

The log shows each version below the primary version, for example `Influencer Version: v4.5.0`.

!!! note "A version stays until you remove it"
    When you add a version, it stays on each new log. On the next day, you type only its number. Until then, the row and the
    log show `not set` (`Influencer Version: not set`), and the card shows the version as an empty field. A change that you
    make here corrects the log. It does not add a line to the log.

## When the software version changes

If the software version changes during the day, for example after an over-the-air update, change it in Today's details. The
app asks **What happened?**

- **It changed during the day.** This adds an entry with the time to the log. The entries before the change keep the previous
  version, and the entries after it use the new version. You can set the time of the change.
- **The version was incorrect.** This corrects the value. The app does not add an entry to the log.

![The Software version sheet: the options It changed during the day and The version was incorrect, From and To versions, a commit and the line that the app adds to the log.](img/software-version.png){ width="270" }

## Starting another log

At the bottom of Today's details, tap **Start a log for a different unit or site**. The app keeps today's log in History and
opens an empty log. The new log keeps only the tester. Use this when you go to a different unit or site on the same day. A new
day has its own log (see [Sharing and the next day](sharing.md#the-next-day)).

# Questions and answers

This page has short answers in groups: [Logging](#logging), [Sharing](#sharing), [Setup](#setup) and [Your data](#your-data). For
the gestures and times in one table, see the [Quick reference](quick-reference.md). For the meaning of a word, see the
[Glossary](glossary.md).

## Logging

**Why does one tap not log an error?**
You must **double-tap** a tile to log an error. Thus, an accidental touch does not make an entry. One tap shows the hint
**Double-tap to log**. See [A day of logging](logging.md#log-an-error-double-tap).

**How do I correct an incorrect entry?**
Tap **Undo** on the message in less than five seconds. After that time, open the **Review** tab. Tap the entry to change its error,
or swipe it left and tap **Delete**. See [Sharing and the next day](sharing.md#review).

**How do I add a note to an error?**
Hold the tile for 0.5 seconds. If you typed a note first, the app adds it to the error. If the note field is empty, the entry opens
and you can type a note. You can also open an entry in Review and type a note there.

**Can I log errors before I enter Today's details?**
Yes. The card at the top shows which fields are empty. Enter them before you share the log, because they are its header.

**What do I do if the error is not on the board?**
Tap **Other…**. It shows all the error types and a search field. If the type is not in the list, tap **Add a new error type**.

**What do I do if the software changes during the day?**
Open Today's details and change the **Software version**. Then select **It changed during the day**. The entries before the change
keep the previous version. See [Today's details](todays-details.md#when-the-software-version-changes).

**Can I log an error without opening the app first?**
Yes, on iPhone and iPad. Use a shortcut, the Action Button or a Lock Screen widget. See
[A day of logging](logging.md#log-from-outside-the-app).

**Can I log without a connection?**
Yes. The app does not use the internet ([Privacy](../privacy.md)).

## Sharing

**What is in the shared log, and what reads it?**
The log has a header, then one line for each entry. An error line has the time, the marker `T|`, the error type, and then a dash and
the note. The downstream ticket indexer reads the `T|` marker. See [Sharing and the next day](sharing.md#share-the-log).

**Can I open my logs in a spreadsheet?**
Yes. In History, tap **Export as CSV**. See [History](history.md#export-as-csv).

**Does Copy log identify a log as shared?**
No. Only **Share log** does this. After you copy a log, it stays as **Not shared**.

**Why does History show that a log changed after I shared it?**
You changed, deleted or added an entry after you shared the log. To send the new version, share the log again.

**The app asked me to start a new log. Where is yesterday's log?**
It stays in History. If you did not share it, the app tells you and shows **Share … log first**. If your session continues after
midnight, tap **Keep … log open**.

## Setup

**How do I add or change an error type, a location or a template?**
Use **Settings**. See [Setting up the board](setup.md).

**Can I delete an error type?**
No, but you can retire it. The app removes a retired type from the board and from Other. The type stays on the entries that you
logged before, so past logs do not change.

**Can each location have a different board?**
Yes. In Settings, tap **Board for** and select the location. See [Setting up the board](setup.md#a-board-for-one-location).

**How do I move my setup to a different phone?**
On the first phone, open **Settings**, **Import or export**, and tap **Export this setup…**. Send the file to the other phone, open it
in Field Test and confirm. A setup file does not contain logs, so your logs do not move. See
[Setting up the board](setup.md#importing-and-exporting-a-setup-file).

**Can I change `T|`?**
Yes. Use **Settings**, **Error prefix**. Change it only if the tool that reads your log uses a different marker.

**Where can I get a sample setup?**
The [home page](../index.md) has a sample setup file. The names in it are not real.

## Reading the screen

**Can I make the text easier to read?**
Yes. The app uses the display settings of the phone. On an iPhone, open **Settings > Accessibility > Display & Text Size**. You can
use these settings:

- **Bold Text** makes all the words in the app heavier.
- **Increase Contrast** makes the grey text, the lines and the borders darker. In the dark appearance, it makes them lighter.
- **Larger Text** makes the text larger.

You can also use the dark appearance. The app changes immediately, and you do not have to start it again. On an Android phone, the
equivalent settings are **High contrast text** and **Bold text** (Android 12 and later), in **Settings > Accessibility**.

## Your data

**Where are my logs?**
Your logs are only on this device, until you share or copy them. The app does not send them ([Privacy](../privacy.md)).

**What occurs if the app closes while I log errors?**
The app saves each entry when you log it. If the app stopped incorrectly, it examines today's log when it opens. If it repairs the
log, it shows a message. See [Where your data is kept](your-data.md) and
[“The app repaired your log”](troubleshooting.md#the-app-repaired-your-log).

**What are the functions of the settings?**
See [Settings](settings.md). It has all the settings and their defaults.

**How do I delete a log?**
In **History**, swipe the log left and tap **Delete**, then confirm. You cannot get a deleted log back.

**What do I do if I have a different problem?**
See [Troubleshooting](troubleshooting.md), or [Support](../support.md).

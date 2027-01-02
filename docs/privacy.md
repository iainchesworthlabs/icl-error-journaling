---
template: marketing.html
title: Privacy
title_tag: "Privacy: Field Test"
description: "Field Test does not collect data about you. This page tells you what the app stores, where, and what goes out of your device."
layout: prose
---
# Privacy

Last changed: 2 January 2027.

**Field Test does not collect data about you.** It has no accounts, no analytics, no advertising and no crash
reporting. It does not send data over the internet. This page explains this in more detail.

<div class="icl-callout"><p><strong>Summary</strong>
Field Test does not collect data about you. It has no account, no analytics, no advertising and no crash reporting. It does not send data over the internet. Your logs and your setup stay on your device. They go out of the app only when you share, copy or export them. The App Store lists the app as Data Not Collected.</p>
<p><strong>You can examine the source code</strong>
The source code is public. Its licence is the GNU General Public License, version 3 or later.</p></div>

## What the app stores

- **Your logs.** The entries of each day, the notes that you type, and the details of the day. The details are the unit, the
  location, the software versions, the date and your name as the tester.
- **People that you add.** Only if you type a name for the second board (see below).
- **Your setup.** The error types, locations and note templates that you make, and your preferences, for example the time
  format.
- **Some settings of the app.** For example: if you closed the tip on the Log screen, if the second board is on, and which
  board you used last. They also include how a shared log shows names, the label of an observation line, and the last version
  whose changes the app showed you. These settings
  are in a small file. They are not in your logs, and they are not in a setup file.

## People you add

For the second board (Observations), you can keep a short list of people. You type a name one time, then you
can select it from the list. The app does not add names to the list. If you do not add a person to a log, the app does not
add a name to that log.

- **Where the names are.** The names are in a file in the storage of the app, and in the database of the app. The record of a
  log has only a number for each person, not the name. To remove a name from the app, open Settings, then People, and select
  Forget. The entries for that person stay, and they show "someone". You can also retire a person. Then the name is not in
  the picker, but it stays on past entries.
- **What goes out of the device.** Only the data that you share or copy. In Settings, you select how the text shows names. The
  default is initials: for "Alex Sample", the text shows "A.S.". You can also select the full name or "someone". Share, Copy
  and Copy log all use this setting, and a CSV file uses it too. The app also uses it when you share a past log again. Review and the board show the full
  name, because they stay on the device. A setup file does not contain people, and you cannot export the list.
- **When you delete a log,** the app deletes its entries and their links to people. It does not remove people from your list.
  To remove a person from the list, use Forget.
- **Names in other text.** If you type a name into a note or an observation, the name is part of that text.
  Forget does not change it.
- **Your device backup** contains the list and the other files of the app. When you forget a person, a backup from before that
  time does not change.
- The developer does not get this data. The app does not send data over the internet.

## The microphone

Field Test uses the microphone only when you dictate a note. The app does not listen until you tap the microphone in the
note field. It stops when you tap the microphone again, after one minute of silence, or when you go out of the app. The first
time, the phone asks you to allow the microphone and speech recognition.

Your phone recognises the words on the phone. The app does not send sound or text to the developer, to Apple or to other
companies. It does not record or keep the sound. If your phone cannot recognise speech in your language on the phone, the
app does not show the microphone. You can remove the permission at any time in the Settings of the phone. Then you can
continue to type notes.

The versions for Windows and Linux do not have dictation, and they do not use the microphone.

## Where it is stored

Your data is only on your device. The app does not copy it to your other devices.

- **iPhone and iPad:** the data is in the storage that the system gives to the app. Other apps cannot read it. The files use the
  data protection of the system. After the device starts again, the files stay locked until you unlock the device for the first
  time.
- **Windows:** the data is in `%LOCALAPPDATA%\field-test`.
- **Linux:** the data is in `~/.local/share/field-test`.

On a computer, the app does not encrypt its files. People who can use your account on the computer, and its administrators, can
read them. Other programs that you start can also read them. To protect the files if you lose the computer,
use the disk encryption of the system.

## What leaves your device

Only the data that you send, and only to the location that you select. There are two exceptions, Shortcuts and the profiler:

- **Share.** When you share a log on iPhone or iPad, the share sheet of the system opens. You select where the log goes,
  for example a chat app, email or Files. The developer does not get it. On Windows and Linux, copy the text or save it
  as a text file. You select the folder.
- **Copy.** When you copy a log, it goes to your clipboard.
- **Export a CSV file.** From version 1.1, you can export the entries of several days from History. On iPhone
  and iPad, the share sheet opens, and you select where the file goes. On Windows and Linux, you select the folder.
- **Export a setup file.** The file goes to the location where you save it or send it.
- **Shortcuts and Siri, from version 1.1.** On iPhone and iPad, the app gives the names of your error types to the system, so that
  the Shortcuts app and Siri can show them. It does not give your logs or your notes to the system.
- **[Profiling](#profiling), from version 1.1.** Only while the profiler is on, a computer on the same network can read times
  and data about your device, and in version 1.3.0 and earlier versions also some files.
- **Open a link.** The app has links to the pages of the project (this site and the source code). A link opens in your
  browser, and the browser makes the connection. The app does not make a connection to the internet.

## The trial in a browser

On the [Try it](try.md) page of this site, you can use the app in your browser. The browser downloads the app from this site, and then
the app runs on your device. Your entries are in the memory of the page. The trial does not send them, and it does not keep them.
When you close or reload the page, they are gone. A log that you copy and a setup file that you export stay where you put them.

## Profiling

From version 1.1, Field Test has a profiler for the people who develop the app. The Tracy program, on a computer on the
same network, can read how much time each part of the app uses. When a computer connects, the profiler sends this data to it:

- Times, and the names of the parts of the app.
- The processor, the memory and the system version of your device.
- The name of your device and the name of the user account, if the system gives them. On a computer, these can include your name.

The profiler does not send your logs, your notes, your setup or the names of people in them by itself. But in version 1.3.0 and
earlier versions, a connected computer can ask for a file by its name. The app then sends the file if the app can open it and the
file is older than the installed app. This can include a log or a setup from before an update. The next version does not have this
function. Until then, keep the profiler off if you do not trust all the computers on the network.

While the profiler is on, the app also announces itself on that network. Any computer on that network can connect. The profiler does not
use the internet.

- **App Store version for iPhone and iPad:** the profiler is off. To turn it on, open Settings, then About Field Test. Tap the version
  to open the changelog, and tap the heading of the newest version five times. Go back, open Developer, and turn on
  Profiling. The app keeps this setting in a small file.
- **Windows and Linux versions:** the profiler is off. You turn it on in the same way.
- **TestFlight test versions for iPhone and iPad:** the profiler is on. You can turn it off on the same page.

While the profiler is on, iOS asks if the app can use your local network. The app operates correctly if you do not allow it.

## Your device backup

If the backup of your device is on, it includes the files of the app. On iPhone and iPad, this is an iCloud backup or a
computer backup. <!-- When Android ships, add: Google's backup on Android. -->The backup is in your account, and the developer
cannot see it. On Windows and Linux, there is a copy only if your backup program
includes the folder of the app. If you do not want your log in a backup, set the backup of the device to off, or delete the log
in the app.

## Deleting your data

- **The log of one day:** delete it in the app (History, then the log).
- **All the data on iPhone and iPad:** delete the app. This also deletes its logs, its setup and its settings.
- **All the data on a computer:** remove the app, then delete its folder. [Where it is stored](#where-it-is-stored) gives the
  folder of each system. If you only remove the app, the folder stays.
- **Backups:** a copy of the data in a backup stays there until you replace or delete that backup.

## Questions

See [Support](support.md). Support is only through GitHub issues.

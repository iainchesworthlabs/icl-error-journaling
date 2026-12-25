# Field Test on a computer

Field Test on Mac, Windows and Linux has the same screens as on an iPad. This page has the differences: the mouse, the keys, how
to share a log, and where your data is. To install the app, see [Downloads](../downloads.md).

!!! note "Summary"
    - **Double-click** a tile to log an error. One click only shows a hint.
    - Right-click an entry to edit, copy or delete it.
    - On Windows and Linux, you share a log when you copy the text or save it as a text file.

## The mouse

The other pages of this guide use the words for a touch screen. On a computer, use the mouse as follows:

| On a touch screen | On a computer |
|---|---|
| Double-tap a tile | Double-click the tile |
| Tap | Click |
| Hold a tile for 0.5 seconds | Hold the mouse button on the tile for 0.5 seconds |
| Swipe an entry left | Right-click the entry, then select from the menu |

## The keys

On a Mac, use Command where this table shows Ctrl.

| Keys | Result |
|---|---|
| **Ctrl+1** to **Ctrl+5** | The app opens that tab. The fifth tab is there only if Observations is on |
| **Ctrl+,** | Settings opens |
| **Ctrl+N** | You can type a note |
| **Ctrl+Z** | The app removes the last entry, while the message with **Undo** shows |
| **Ctrl+F** | You can search in today's log |
| **Ctrl+Shift+C** | The app copies today's log |
| **Ctrl+Shift+S** | You can share today's log |
| **Ctrl+O** | You can import a setup file |
| **Escape** | A sheet closes, or the app goes back one page |

You can also use the app without a mouse. **Tab** moves to the next control, and a ring shows the control that you are on.

| On | Keys | Result |
|---|---|---|
| A tile | **Arrow keys** | You move to a different tile |
| A tile | **Enter** or **Space** | The app logs the error. One press is sufficient |
| A tile | **Shift+Enter** | The app logs the error with a note |
| An entry | **Up** and **Down** | You move to a different entry |
| An entry | **Enter** or **Space** | The entry opens |
| An entry | **Ctrl+C** | The app copies the entry |
| An entry | **Delete** | The app deletes the entry, or asks you to confirm |
| An entry | **Shift+F10** or the menu key | The menu of the entry opens |

On a Mac, the same commands are in the menu bar.

## Share a log

Open **Review** and click **Share log**.

- **On a Mac,** the share menu of the system opens. Select where the log goes.
- **On Windows and Linux,** select **Copy the text** or **Save as a text file**. The app then shows the log as **Shared**. If you
  close the sheet or the save window, the log stays as **Not shared**.

**Copy log** operates as on a phone: it does not identify the log as shared.

## Open a setup file

Double-click a setup file (`.ejconfig`). Field Test opens, shows the contents of the file and asks you to confirm before it changes
your setup. You can also open **Settings**, then **Import or export**.

## Where your data is

| System | Folder |
|---|---|
| Mac | `~/Library/Containers/com.iainchesworthlabs.fieldtest` |
| Windows | `%LOCALAPPDATA%\field-test` |
| Linux | `~/.local/share/field-test` |

Do not change the files in this folder. The app does not send your logs to your other devices. To use the same board on two
devices, export the setup on one device and import it on the other. [Privacy](../privacy.md#where-it-is-stored) tells you who can
read the files.

## If the app does not start

**Windows shows "Windows protected your PC".**
Windows does not know the certificate of the installer. See [The Windows warning](../downloads.md#windows-warning).

**On Linux, the app does not start.**
Start `field-test` in a terminal and read the message.

- If the message contains `GLIBC` or `GLIBCXX`, your system is older than the [system requirements](../downloads.md#linux).
- If the message contains `cannot open shared object file`, a library is missing. The `.deb` and `.rpm` packages install the
  libraries that are necessary. The `.tar.gz` file does not.
- If the message contains `xcb`, the app cannot connect to the display. On a system with Wayland, XWayland is necessary.

If the problem continues, send the words of the message to [Support](../support.md).

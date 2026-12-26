# Mac, Windows and Linux apps

Field Test for the desktop. The apps have their own releases, and the App Store release of 1.1 for iPhone and iPad does not
wait for them. This page replaces the Stage 12 page (`git show 2185fd7^:docs/plan/stage-12.md`), which has the reasons behind
the parts that are kept.

## Decisions

Made by Iain on 23 Dec 2026:

- The desktop apps have their own thread of work and do not hold up the App Store release.
- The Mac app goes out through the Apple App Store, so macOS becomes a platform of the existing app record.
- The Windows and Linux apps are not released through an app store.
- The Windows and Linux apps are free to download, and the site has links to donate through GitHub Sponsors and Buy Me a
  Coffee.
- The site gets a free trial of the app that runs in the browser (WebAssembly). It opens with sample data and keeps no entries.

Proposed here. Merging this page agrees to them:

| # | Question | Proposal | Why |
|---|---|---|---|
| 1 | Where Windows and Linux are downloaded | GitHub Releases of this repository, linked from the Field Test site | It is how Cubeulator is released, with the same checksums, signatures and approval step |
| 2 | Package formats | Windows: an NSIS installer. Linux: `.deb`, `.rpm` and `.tar.gz` | The same as Cubeulator. x64 only at first |
| 3 | Windows signing | The `SIGN_WINDOWS` switch of the organisation: `false` or `test` now, `production` when a service is chosen | See [Windows signing](#windows-signing) |
| 4 | Mac identifier | `com.iainchesworthlabs.fieldtest`, the same as the iPhone app | One listing for iPhone, iPad and Mac needs one identifier |
| 5 | Mac computers | Apple silicon, macOS 14.4 or later | 14.4 is the minimum of Qt 6.12. An Intel build doubles the Mac build time |
| 6 | Share on Windows and Linux | Copy, and "Save as" to a text file. Both count as shared | Windows has a share window, but few desktop programs take text from it |
| 7 | Data when the app is removed | The Windows uninstaller and the Linux packages leave it in place | An entry must not be lost because a program was removed |
| 8 | Updates on Windows and Linux | The user downloads the new version | A check for updates is a network call, and the privacy policy says that the app makes none |

## What exists

The app compiles for all three systems. macOS and Linux are built and tested in CI, and Windows was built on the
developer machine only. The window opens at the size of a phone, follows the window size, and honours a minimum size. The
platform bridge uses the stubs of `libs/ios_bridge/src/platform/desktop/`: there is no share, and the file chooser is Qt's.

## Pull requests

| # | Content | Platforms |
|---|---|---|
| 1 | This page. The Windows installer and the Linux packages, unsigned, built and started in CI (`desktop-build.yml`). The Windows data folder moves to `%LOCALAPPDATA%` | Windows, Linux |
| 2 | The Mac App Store bundle: icon, property list, privacy manifest, App Sandbox, and a check script. Unsigned in CI | Mac |
| 3 | Desktop behaviour with no new screens: one running copy, the day check at midnight and after sleep, a clean end at sign-out, the remembered window | All |
| 4 | Share: the system share menu on the Mac, copy and "Save as" on Windows and Linux. A setup file opens the app | All |
| 5 | Mouse and keyboard: right-click menus, shortcuts, focus, Escape closes a sheet, the scroll wheel. The Mac menu bar | All |
| 6 | The desktop jobs of `release.yml`: Windows and Linux files on the GitHub release, the Mac build to TestFlight | All |
| 7 | The Field Test site: downloads, user guide and privacy page. See [The site](#the-site) | All |
| 8 | The trial in the browser. See [The trial in the browser](#the-trial-in-the-browser) | Web |

Pull request 5 changes screens, so it starts after the screens of 1.1 have merged, with mock-ups first where a control is new.

## Mac

- **App record.** Add the platform in App Store Connect (the app, Add Platform, macOS). It makes a macOS version with its own
  screenshots, description and review, and it does not change the iOS version. A platform can be removed only while it has no
  build, so add it when pull request 2 has merged and not before
  ([Apple](https://developer.apple.com/help/app-store-connect/create-an-app-record/add-platforms/)).
- **Signing.** The Mac App Store needs a macOS App Store provisioning profile for the identifier, and a Mac Installer
  Distribution certificate for the package, beside the Apple Distribution certificate that the iPhone app uses.
- **Sandbox.** The store requires the App Sandbox. The app needs one permission in it: read and write files that the user
  selects (setup files). The profiler would need another, to accept connections, so the Mac store build has no profiler unless
  Iain wants it.
- **Risk: Qt.** Qt's documentation says that a store build needs Qt configured with `-feature-appstore-compliant`
  ([Qt](https://doc.qt.io/qt-6/macos.html)). CI uses Qt's prebuilt kit. Whether that kit passes Apple's check for private
  functions is known only after an upload to TestFlight. If it fails, CI has to build Qt for the Mac.
- **Testing.** There is no Mac on the developer machine. CI builds and starts the app, and TestFlight for Mac puts it on a real
  one.

## Windows signing

An unsigned installer shows a SmartScreen warning. The options, checked on 23 Dec 2026:

| Option | Cost | Condition |
|---|---|---|
| Stay unsigned, or sign with the organisation's own test certificate | None | Windows warns on every other computer |
| [SignPath Foundation](https://signpath.org/terms) | None | An application, which they can refuse. The project must have released a Windows version already, needs a code signing policy page, and Windows shows SignPath Foundation as the publisher |
| [Azure Artifact Signing](https://learn.microsoft.com/en-us/azure/artifact-signing/quickstart) | A monthly fee | Open to organisations in Australia. Individual developers must be in the United States or Canada |

Proposed: release the first version with the organisation's test signature, and then apply to SignPath Foundation. If Iain
Chesworth Labs is a registered organisation, Azure Artifact Signing shows its own name as the publisher.

## Where the data is

| System | Folder |
|---|---|
| Windows | `%LOCALAPPDATA%\field-test`. It was the roaming `%APPDATA%\field-test`, which Windows can copy between computers. The journal allows one writer. Development builds do not move old data |
| Linux | `~/.local/share/field-test` |
| Mac | `~/Library/Containers/com.iainchesworthlabs.fieldtest/Data/Library/Application Support/field-test`, in the sandbox |

## The site

Iain asked on 23 Dec 2026 for the site to be updated with the desktop apps, downloads included. A merge that changes the site
publishes it, so this is a pull request of its own, and it merges when the files can be downloaded. If the Mac app and the
Windows and Linux apps come out on different days, each has its own pull request.

| Page | Change |
|---|---|
| Downloads (new) | One entry for each system: the App Store for iPhone, iPad and Mac, and the installer and packages on GitHub Releases for Windows and Linux. The system requirements, how to install, how to check the checksum and signature, and the Windows warning if the installer has no public certificate |
| Home | The title, description and price line name the new systems. A link to Downloads beside the App Store link |
| Questions, support | Which systems the app runs on, what it costs on each one, and how to update on Windows and Linux |
| Privacy | Where the data is on each system, who can read it there, and what backs it up |
| User guide | Installation, mouse and keyboard, sharing on a computer, and what to do when a package does not start |
| `docs/icl-app.json` | The tags that the Iain Chesworth Labs home page shows |

The Windows and Linux apps are free. The Downloads page has two links to donate, GitHub Sponsors and Buy Me a Coffee, beside those
two entries only. They are plain links, with no script or widget from either service. They stay out of the apps and away from the
App Store entry, because the app is a purchase there. `.github/FUNDING.yml` names the same two pages, for the Sponsor button of the
repository. Iain opens both accounts.

## The trial in the browser

The trial is the same app built for WebAssembly, on a page of the site that Home and Downloads link to. It comes after the first
Windows and Linux release and holds up nothing.

- **Data.** Each visit starts with the made-up names and error types of the sample setup file. The log is kept in memory, and the page
  says that entries are gone when it closes. A browser can delete the data of a site (Safari does after seven days of use without a
  visit, [MDN](https://developer.mozilla.org/en-US/docs/Web/API/Storage_API/Storage_quotas_and_eviction_criteria)), so a browser is
  not a place for the only copy of a log.
- **Build.** The Emscripten and Qt versions are pinned together, and the browser is one more folder under `src/platform/`. Storage
  runs on the only thread of the page, so the page needs no isolation headers and no service worker, unlike Cubeulator's
  ([Building](../building.md#the-trial-in-a-browser)).
- **First step.** A build that starts in Chrome, Edge, Firefox and Safari, with the size of the download and the time to the first
  screen measured. If the numbers are bad, the trial is looked at again before more is built. Result (December 2026): 13 MB, and the tiles
  show 1 to 3 seconds after the download, in Chromium, Firefox and WebKitGTK.
- **Privacy page.** It says that the trial runs on the reader's computer and sends nothing.

## Exit gate

On a real computer of each system, with the package from the release workflow: it installs, opens a setup file, logs a day with
the mouse and then with the keyboard, shares the log, shows the new-day question after midnight in a window that stayed open, keeps
every entry when the process is ended, and updates to the next build with its data.

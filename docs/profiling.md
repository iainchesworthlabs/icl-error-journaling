# Profiling with Tracy

`ej::profiling` (`libs/profiling`) is the project's way into [Tracy](https://github.com/wolfpld/tracy): the zone macros that
code uses, and the switch that starts the profiler.

## What a build has

| Build | Tracy compiled in | Profiler started | Developer page |
|---|---|---|---|
| Debug (`linux-debug`, `macos-debug`) | yes | at launch | listed on About |
| TestFlight (`ios-release`) | yes | at launch | listed on About |
| App Store (the same build) | yes | only by the switch | after five taps in the changelog |
| Release for a computer | yes | only by the switch | after five taps in the changelog |
| Android, the Mac App Store (`macos-app-store`), sanitizers, coverage | no: the macros are empty | never | as above, and it says there is no profiler |

The hidden `tracy` preset sets `ICL_ENABLE_TRACY` and the vcpkg feature `profiling`. `libs/profiling/CMakeLists.txt` picks
`tracy/` or `none/` for `error_journaling/profiling/zones.hpp`, and `control_tracy.cpp` or `control_none.cpp`, so no code tests
a macro to know which build it is in. Android has no Tracy because its package asks for no network permission. The smoke test
never starts the profiler.

The Mac app for the App Store has no Tracy because it runs in Apple's sandbox, and its entitlements give it no network. To
profile a Mac, use `macos-debug` or `macos-release`.

The App Store and TestFlight get the same build. `bridge::build_channel()` tells them apart by the receipt that the system
gives the app: TestFlight's is a sandbox receipt. **A copy that Apple's reviewers install has a sandbox receipt too**, so it
behaves like TestFlight: the profiler starts, and iOS may ask to allow the local network. The notes for App Review must say so.

## The Developer page

In Settings, About. Where it is not listed: tap **Version** to open the changelog, tap the heading of the newest version five
times quickly, and go back to About.

- **Profiling** starts the profiler now and at every launch. Off takes effect at the next launch: Tracy cannot stop while
  the program runs. A choice that is the build's default is not kept, so a TestFlight copy that is replaced by the App
  Store's stops profiling.
- **Wait for Tracy** has the next launch start the profiler and wait up to 10 seconds for Tracy to connect, before the
  storage opens and the screens load. Tracy records nothing before it connects, so this is how to record a whole launch. It
  is for one launch only.

The switches are kept in `developer.ini`, beside the data and outside the store. The file exists only once a switch has been
changed.

## Connecting

Use a Tracy profiler of the version in `cmake/ports/tracy/vcpkg.json`: another version refuses the connection. On the same
network, type the device's address in the Connect field. The Developer page shows it while the profiler runs; where there are
several, use the one of the network that the computer is on. It leaves out mobile data and VPNs. Tracy's own list of clients
needs Apple's multicast entitlement, which the app does not have, so it does not show an iPhone. iOS asks once to allow the
local network, and nothing connects until that is allowed.

Keep the app in front while you connect. iOS suspends an app in the background and closes the port it listens on, which
Tracy's client does not notice by itself. When the app comes back, `DeveloperModel` calls `profiling::listen_again()`, which
opens the port again.

The profiler listens on TCP port 8086 and announces itself on the local network. Anyone on that network can connect while it
runs, and sees zone names, timings, and what Tracy says about the device: the processor, the memory, the system version, and
the user and host names where the system gives them. **A zone, a plot or a message never holds what a person typed.** The
privacy page says what the profiler sends: keep the two the same.

## The client

vcpkg's own port builds Tracy's client without on-demand profiling or a manual lifetime. The overlay port `cmake/ports/tracy`
(named in `vcpkg.json`) builds it with:

- `TRACY_MANUAL_LIFETIME` and `TRACY_DELAYED_INIT`: the profiler does not exist until `profiling::start()`, so a build that
  ships opens no socket until it is asked to.
- `TRACY_ON_DEMAND`: nothing is recorded until a profiler connects.
- No `TRACY_ONLY_LOCALHOST`, so that a computer reaches a phone.
- `TRACY_NO_CRASH_HANDLER`: a crash is the system's to report.
- `TRACY_NO_CODE_TRANSFER`: without it, a connected profiler can read any file that the program can open and that is older
  than the program. The profiler cannot show the machine code of a function.
- `listen-again.patch`: adds `tracy::ListenAgain()`, for the port that iOS took.

## Zones

```cpp
#include "error_journaling/profiling/zones.hpp"

EJ_PROFILE_ZONE("store: open log");         // to the end of the scope
EJ_PROFILE_FRAME();                         // one frame of the window
EJ_PROFILE_PLOT("gpu: frame ms", gpu_ms);   // a value over time
EJ_PROFILE_MESSAGE("app: put away");        // an event with no duration
EJ_PROFILE_THREAD("storage");               // names the thread
```

A name is a string literal, `"<area>: <what>"`, in lower case. Every macro first asks whether the profiler was started, which
is one atomic load. A new target links `ej_profiling` to use them. Work that starts in one function and ends in another uses
a `profiling::ZoneSpan`.

| Area | What it covers |
|---|---|
| `app`, `launch` | the start (storage, QML), the lifecycle events, and a message for each mark of the launch |
| `render`, `gpu` | each frame of the window, and the GPU's time |
| `session`, `board`, `timeline`, `log`, `undo`, `picker`, `history`, `people`, `settings`, `about`, `day`, `draft` | the view-models: a tap, the rows and tiles that it changes, a page that opens |
| `storage` | the storage thread: each job, the jobs that wait, and the results that go back |
| `store`, `journal`, `recovery` | SQLite, the journal files with their sync to disk, and the recovery at launch |
| `setup`, `export`, `share` | the setup file in and out, the text of a log, the share sheet |
| `haptics`, `dictation` | the calls into the system |

A message `screen: <name>` marks each screen that shows (`shownScreen` in `AppShell.qml`). Give a zone to work that can take a
noticeable part of a frame or that a slow frame would leave unexplained, not to every function: a zone costs a little time in
a recording, and a full timeline is hard to read.

`profile_frames()` (`apps/app/src/profiling/`) marks each frame of the window and plots `render: sync ms`, `render: render ms`
and `gpu: frame ms`. The GPU figure is the time of the whole frame, from the scene graph's timestamps. They are asked for only
when the profiler starts with the app, so after the switch is turned on the GPU's time shows from the next launch. Tracy does
not see inside QML: Qt Creator's QML Profiler shows that.

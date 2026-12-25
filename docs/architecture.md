# Architecture

```text
libs/core/            ej_core: QtCore only; the domain model (Stage 1), namespace `ej`
  include/error_journaling/  public headers: uuid.hpp, ids.hpp (EntryId, ErrorTypeId, NoteTemplateId, LocationId, InteractionTypeId, PersonId, LogId),
                             header_field.hpp, result.hpp (the std::expected conventions), version.hpp,
                             timestamp.hpp, time_zone_provider.hpp (Qt implementation in src/qt_time_zone_provider.cpp,
                             the only file that includes QTimeZone), time_format.hpp, day_prompt.hpp,
                             configuration.hpp (the configuration file: schema, import, export)
                             error_phrase.hpp (the phrase of an error type, with {unit}), csv_export.hpp (one CSV row for
                             each entry, from the same words as the log), error_counts.hpp (errors by type over days),
                             error_details.hpp (the answers an error entry keeps, and the one text that stores them)
                             The optional interactions board: interaction.hpp
                             (`InteractionType`, the line patterns with {person} and {value}, the 20-person pick rule),
                             person.hpp (`Person`, the name rules, the name levels full, initials and hidden, and the
                             text of a {person} slot); `InteractionEntry` is in entry.hpp and its `"v":3` journal record
                             (kind `observation`; `"v":2`, kind `interaction`, is the earlier spelling and is still read)
                             in journal_record.hpp
                             Storage contract (Stage 2, no file or database access): log_repository.hpp (the
                             `LogRepository` interface, `DeleteConfirmation`), storage_error.hpp, clock.hpp,
                             journal_record.hpp (the journal record types, their one-line JSON encoding and CRC),
                             stored_log.hpp (what each operation does to a log: shared by every repository and by
                             recovery), recovery_report.hpp, utf8.hpp
                             The log and its text: entry.hpp, log.hpp, header_history.hpp, header_values.hpp,
                             unit_number.hpp, software_version.hpp, extra_versions.hpp, note_template.hpp, iso_date.hpp,
                             export_format.hpp and export_renderer.hpp (the shared text)
  src/                       implementation files, one per component
  tests/                     Catch2 tests, all labelled `unit`
    golden/                  expected export files, compared byte for byte (docs/testing.md)
    fixtures/                other input files for tests
    golden.hpp, golden.cpp   the golden comparison helper
    fake_time_zone_provider.hpp  fixed-offset TimeZoneProvider for deterministic tests
    storage_samples.hpp      sample data (fictional stand-ins) shared with the storage tests
    golden_scenarios.hpp     the scenarios behind the golden files; built with golden.* as the library
                             `ej_core_test_support`, which the view-model tests link too
libs/storage/         ej_storage: the repositories behind `LogRepository` and the journal files (Stage 2); links ej_core, QtSql
                      privately
  include/error_journaling/  memory_log_repository.hpp, sqlite_log_repository.hpp (no Qt SQL type in the header),
                             journal.hpp (the `Journal` the repository appends to; `NullJournal`), file_journal.hpp
                             (the journal of record on disk: one file per log, archived ones under journal/archive/),
                             journal_writer.hpp, journal_reader.hpp (`scan_journal`: the rules of section 5.2),
                             journal_file.hpp (`JournalFile`, the interface under the writer), recovery.hpp
                             (`Recovery::run`, called at launch before the board appears), crash_point.hpp
                             (`CrashPoint` and `CrashHook`, the places the kill harness ends the process),
                             store_lock.hpp (`StoreLock`: one running copy for each data folder),
                             draft_store.hpp (`DraftStore` and the `DraftTimer` interface under it: the note draft,
                             written at most 300 ms after it changes), migrator.hpp (`Migrator`: schema migrations with a
                             backup copy and a marker; the product's steps take version 1 to 6: `day_log.changed_since_share`,
                             `day_log.extra_versions`, and the interaction entries with the `person` cache, which rebuilds
                             `entry` so that its kind may be `interaction`, and the rename of Interactions to Observations in
                             version 5, which rebuilds `entry` again and renames the three tables, and
                             `error_entry.details` in version 6), people_journal.hpp (the records of
                             `people.jsonl`: add, rename, retire, touch, move (`set_person_location`) and forget a person, their CRC and the state they
                             fold to) and people_store.hpp (`PeopleStore`: the list of people, a journal of its own with
                             its own sequence numbers and lock, and `PeopleCache`, which the SQLite repository implements for
                             its `person` table), storage_location.hpp (the folders of one store)
  src/                       one file per component; quarantine (where recovery puts what it replaces), journal_seed
                             (a journal written again from a log), schema_v5.hpp (the tables of the second board, shared by the
                             new database and the migration step)
  src/platform/              the pieces that differ by operating system, with one directory per system (linux, macos,
                             ios, android, windows) defining the same functions from the same headers: durable_sync
                             (`fsync`, `F_FULLFSYNC`, `FlushFileBuffers`), file_lock (an exclusive lock that refuses a
                             second writer), file_protection (data protection on iOS; on Android it applies nothing,
                             because the app's internal storage is credential-encrypted, and reads back the class from
                             the path with `android_protection.hpp`, which is portable and tested everywhere; a stub
                             elsewhere; `protect.hpp` decides which paths get it). CMake picks the directory
  tests/                     contract_cases.hpp: one typed suite for `LogRepository`, instantiated by
                             test_contract_memory.cpp (`unit`) and test_contract_sqlite.cpp (`integration`);
                             test_sqlite_repository.cpp (schema, settings, the write path W1 to W7, damaged files);
                             test_journal_reader.cpp (J1 to J12) and test_journal_writer.cpp with lossy_file.hpp (a
                             file that loses power; `unit`); test_file_journal.cpp and test_platform_files.cpp (real
                             files, the lock, the repository over the file journal; `integration`);
                             test_recovery.cpp with recovery_fixture.hpp (a populated store, copied and damaged for
                             each case: C1 to C16, J1 to J12, X1 to X3; `integration`);
                             test_draft_store.cpp (`unit`, on fake_draft_timer.hpp) and test_draft_store_sqlite.cpp
                             (`integration`); test_migrator.cpp with migration_steps.hpp (test-only steps; `integration`); kill/ (`system`: ej_kill_worker, the child process, ej_kill_driver, the
                             Catch2 program that kills it and checks the store, and the workload they share);
                             perf/test_launch_cost.cpp (`perf`: the launch check on a year of logs);
                             test_people_journal.cpp (`unit`), test_people_store.cpp and test_interaction_storage.cpp (the
                             step from schema 3 to 4, recovery of interactions and people, no name in a log journal;
                             `integration`), test_legacy_interactions.cpp with legacy_store.hpp and fixtures/legacy-interactions/
                             (a store the build before the rename of Interactions to Observations wrote: the step from
                             4 to 5, a lost database rebuilt from old journals, old records under new; `integration`); people_names.hpp (the stand-ins the tests use as people);
                             helpers: temp_dir.hpp, raw_db.hpp (a second connection), recording_journal.hpp
libs/profiling/       ej_profiling: Tracy's zones and the switch that starts the profiler, or empty ones (profiling.md), namespace
                      `ej::profiling`. Its Tracy port is in cmake/ports/, the window's frames in apps/app/src/profiling/
libs/ios_bridge/      ej_ios_bridge: what Qt does not cover on an iPhone, one small interface per capability, namespace
                      `ej::bridge`
  include/error_journaling/
    share.hpp haptics.hpp            the capability interfaces (Share, Haptics) and their value types; each has a
                                     `make_<name>()` factory defined once per platform
    platform_services.hpp            PlatformServices: a struct of unique_ptr to the capabilities, and
                                     make_platform_services(), one line per capability
    share_presenter.hpp              SharePresenter: the portable decisions around a Share (exactly one of text and file,
                                     valid UTF-8, one sheet at a time, a temporary file deleted on every outcome, unless the Share
                                     retains shared files, as on Android) and purge_directory for the launch purge
    android_haptics_plan.hpp         the HapticFeedbackConstants value of each HapticKind by API level, portable and tested
    android_system_plan.hpp          the names of the timing marks, the process start time from /proc/self/stat, the text scale
                                     of Android's fontScale (the iOS range), what counts as Reduce Motion, High contrast text
                                     (Increase Contrast) and Bold text, portable and tested
    android_import_plan.hpp          the Android setup-file decisions (the private copy directory `ej-import`, the copy cap one
                                     byte above the importer's limit, the picker's types, the picker's result codes)
    android_share_plan.hpp           the Android share decisions (inline text or a file above 256 KB, how the chooser's end
                                     maps to a ShareOutcome), portable and tested on the desktop
    accessibility_settings.hpp       AccessibilitySettings (Stage 4, 4.3): text scale from the content size category,
                                     Reduce Motion, Increase Contrast, Bold Text, VoiceOver, and a change notice; the
                                     category-to-scale table is portable
    build_channel.hpp                BuildChannel: a Debug, TestFlight, App Store or other release build, for the profiler's default
    document_types.hpp               the setup file's type identifier, extension, description and size limit, one
                                     constant each; tools/ci/check_ios_plist.py compares Info.plist.in with them
    dictation.hpp                    Dictation: speech to text on the device only; `available()` is false where the device
                                     cannot do that, and the microphone is then not shown
    window_limits.hpp                WindowLimits: the smallest size of a resizable window (Stage Manager on iPadOS)
    document_picker.hpp              DocumentPicker (UIDocumentPickerViewController as copy; UNAVAILABLE on the desktop)
    open_file_filter.hpp             OpenFileFilter: the QFileOpenEvent the system sends for an opened file, queued
                                     until the importer is ready
    config_importer.hpp              ConfigImporter: size check, hand to SettingsModel::loadImport, delete the file on
                                     every outcome; purge_import_leftovers at launch
    config_exporter.hpp              ConfigExporter: SettingsModel::exportTo into a temporary .ejconfig, then the share
                                     sheet (QmlBridge::shareTemporaryFile), which deletes it
    setup_files.hpp                  SetupFiles, the QML singleton over the importer, the picker and the exporter: a file from
                                     the picker or opened by the system arrives as `fileReady`
    background_tasks.hpp             BackgroundTasks (beginBackgroundTaskWithName on iOS; tokens only on the desktop)
    lifecycle.hpp                    LifecycleCoordinator: on inactive, inside a background task, flush the draft and
                                     drain the writes; on active, tell the haptic policy and run the day check once the
                                     store is ready; at quit, flush. Plain C++ over functions, so a test needs no model
    lifecycle_adapter.hpp            LifecycleAdapter: the only code that listens to Qt for it (applicationStateChanged,
                                     aboutToQuit)
    shortcuts.hpp                    Shortcuts: the error types that the "Log an error" action offers (Shortcuts app, Action
                                     Button), and what it asks for. iOS only; shortcuts_hooks.h is the C between it and Swift
    log_requests.hpp                 LogRequests: what the action and the Lock Screen widget ask the app to log, queued until
                                     the shell can log it as a tile does; reads the widget's address (fieldtest://log)
    haptic_policy.hpp                HapticPolicy: when to prepare the generators (board visible, application active, an
                                     optional keep-alive), against an injected clock
    perf_marks.hpp, launch_tracker.hpp
                                     PerfMarks (os_signpost marks for Instruments, the launch log line) and LaunchTracker
                                     (when the board is usable, reported once)
    timing_stats.hpp                 the last, median and worst of the tap times that the changelog page shows
    qml_bridge.hpp                   QmlBridge, the QObject QML sees, over the capabilities (ej_qml_bridge)
  src/platform/ios/      Objective-C++ (.mm, -fobjc-arc), built for iOS: share.mm, haptics.mm, perf_marks.mm, accessibility_settings.mm, document_picker.mm, background_tasks.mm, dictation.mm, window_limits.mm and the internal
                         top_view_controller.mm shared by the presenters
  src/platform/android/  C++ with JNI (QJniObject) and the Java in apps/app/packaging/android/src: share.cpp, haptics.cpp,
                         document_picker.cpp (the picker, and a file another app opens or sends, posted as a QFileOpenEvent),
                         perf_marks.cpp (ATrace and logcat), accessibility_settings.cpp (font size, Remove animations,
                         TalkBack, High contrast text, Bold text), dictation.cpp, window_limits.cpp, and background_tasks.cpp, which is the desktop implementation on purpose: Android has
                         no grace period to ask for, and the portable LifecycleCoordinator flushes on going inactive
  src/platform/desktop/  stubs with the same file stems, built everywhere else
apps/app/             ej_app: the Qt Quick application (executable error-journaling)
  qml/                the module ErrorJournalingApp (the URI differs from the executable name). Every .qml under it is
                      found by a glob (qml/qml_files.cmake). theme/ holds the token singleton `Theme`, `SafeFrame` and the `Keyboard` singleton;
                      components/, screens/ and shell/ hold the interface. Main.qml is the window and
                      shell/AppShell.qml is everything in it; platform/<ios|desktop>/ holds what differs by platform
  src/platform/       data_folder.cpp, the folder the data is kept in: windows/ and default/ (every other system).
                      shell_behaviour.cpp, what the application does itself on a computer: desktop/, and mobile/ (nothing)
  src/desktop/        ej_desktop, not built for a phone: running_copy.* (one copy for each data folder), day_turn.* (the day
                      check in a window that stays open), session_end.* (the draft is kept at sign-out), window_memory.*
                      (the size and place). platform/<system>/ holds the signals, the right to come to the
                      front, the Mac's share menu (share_menu.mm) and whether there is a menu bar; posix/ is for the Mac and Linux
  src/                main.cpp (builds the root and hands the models to QML), app_root.* (`ej_app_root`: the composition root,
                      the product's environment and the opening of the store), qt_clipboard.* (the QtGui clipboard)
  src/viewmodel/      ej_viewmodel: the thin QObject layer between the core and storage and QML (Stage 3), namespace
                      `ej::viewmodel`; every .cpp and .hpp here is picked up by a glob (see below). Headers are
                      included as "viewmodel/<name>.hpp"
                        environment.hpp      Scheduler (monotonic one-shot timers), IdGenerator, DeviceZone, and the
                                             `Environment` struct of references that also holds the core `Clock`
                        storage_gateway.*    StorageGateway (post a job and a completion; `run` is the typed form),
                                             StorageContext (the repository and the ConfigStore), ThreadedStorageGateway
                        config_store.hpp     ConfigStore: where the configuration file and the import and export files
                                             are read and written, on the storage thread
                        feedback_sink.*      FeedbackSink: touch acknowledgement (the impact haptic, before a commit)
                                             and confirmation (after a commit); PlatformFeedbackSink, NullFeedbackSink
                        clipboard.hpp        Clipboard (the QtGui implementation is in src/qt_clipboard.*)
                        configuration_source.hpp  ConfigurationSource and ConfigurationObserver (the read side) and
                                             ConfigurationEditor (the one write the Other sheet makes)
                        log_observer.hpp     LogChange and LogObserver
                        open_log_source.hpp  OpenLogSource and OpenLogObserver
                        observer_list.hpp    ObserverList<T>, the observer set the services share
                        move_only_function.hpp  MoveOnlyFunction, a stand-in for std::move_only_function (Apple libc++ lacks it)
  tests/ui/           the tests of the QML: *_test.cpp (`ui`, or `perf` for a case tagged [perf]), rig/ (UiRig, the
                      cross-cutting checks, the main), stubs/ (QML used by the rig's own tests), perf-budget.json
  tests/viewmodel/    test_*.cpp (`unit`), integration/*.cpp (`integration`), perf/*.cpp (`perf`, built only when the
                      directory has files), support/: the test support (docs/testing.md)
  packaging/desktop.cmake  what is installed and packaged on Windows (windows.cmake, windows/), Linux (linux.cmake, linux/) and
                         a Mac (macos.cmake, macos/)
  packaging/ios.cmake    bundle properties, signing and the plugin defaults of Qt's iOS kit
  packaging/ios/intents/ the "Log an error" action (Swift, in the application target)
  packaging/ios/widget/  the Lock Screen widget (Swift, an extension with its own bundle and profile; it shares no data)
  packaging/ios/         Info.plist.in, asset catalogue (icon, launch colour, launch image), verify_app.sh
cmake/icl/            vendored CMake modules from icl-common-infra (do not edit)
tools/                project scripts, baselines and coverage floors (ci/check_ios_plist.py, ci/check_platform_layout.py)
  launch_image/        ej_launch_image: a desktop tool that draws the launch image (qml/screens/launch/LaunchSkeleton.qml,
                       light and dark) into the iOS asset catalogue and checks that the PNGs there are current (Stage 5, 5.8)
  dataset/             ej_dataset: a desktop tool that writes the one-year fictional store for the device measurements
```

## Targets

| Target | Kind | Depends on |
|---|---|---|
| `ej_profiling` | static library: the profiling macros and the control of the profiler (`docs/profiling.md`) | Tracy, QtCore and QtNetwork where the preset has Tracy; otherwise nothing |
| `ej_core` | static library, C++23 | QtCore, `ej_profiling` |
| `ej_storage` | static library: the in-memory and SQLite repositories, the journal files, recovery, the note draft and migrations | `ej_core`, QtSql |
| `ej_ios_bridge` | static library; Objective-C++ on iOS, C++ with JNI on Android, a stub elsewhere | the system's frameworks on iOS; QtCore and QtGui on Android; nothing elsewhere |
| `ej_qml_bridge` | static library; the `QmlBridge` QObject QML calls, over the `ej_ios_bridge` capabilities, and `SetupFiles` | `ej_ios_bridge`, QtCore, QtGui |
| `ej_viewmodel` | static library: the view-model layer of Stage 3; no Qt Quick and no QtGui, so its tests run without a display | `ej_core`, `ej_storage`, `ej_ios_bridge`, QtCore |
| `ej_app_root` | static library: `app::AppRoot` (the composition root), `ProductionEnvironment`, `start_sqlite_storage`; QtCore only, so the headless tests build the app the way `main.cpp` does | `ej_viewmodel`, QtCore |
| `ej_desktop` | static library, not built for a phone: what a computer leaves to the application (`src/desktop/`) | `ej_storage`, `ej_profiling`, QtGui |
| `ej_app` | Qt Quick executable (`error-journaling`) | the libraries above, Qt Quick |

`apps/app/CMakeLists.txt` finds the sources of `ej_viewmodel` with `file(GLOB ... CONFIGURE_DEPENDS)` over `src/viewmodel/`,
and `apps/app/tests/viewmodel/CMakeLists.txt` does the same for the tests, so a work package adds its files without
editing CMake. The view-model layer owns one storage thread (`ThreadedStorageGateway`: a `std::thread` joined in the
destructor, because Apple libc++ keeps `std::jthread` behind an experimental flag). The repository and the configuration
store are used only on that thread; the GUI thread keeps a mirror of what it shows and changes it when a commit has
succeeded.

Each library has tests with the `unit` label. `ej_ui_tests` tests the QML, and two more `ui` tests run the program itself (`app.smoke`
starts it, with a data folder of its own, without a display and waits for the first frame; `app.version` answers `--version`). The application is the iPhone
application on iOS (portrait only on the phone, any orientation and window size on an iPad, laid out inside `SafeArea.margins`) and a desktop program on macOS, Windows
and Linux. The desktop packages and the Mac bundle are built and tested in CI and are not released yet
([Building](building.md#desktop-packages)). The Android application is built and smoke-tested in CI and is not released.

### One running copy

The first copy takes the lock on `running.lock` in the data folder (`StoreLock`, `libs/storage`) before recovery, and holds it until
the process ends. A later copy finds the lock held, puts a request in `requests/` and ends when the running copy has taken it. The
running copy watches that folder and brings its window to the front. Files are used because the application has no network code apart from the profiler, and
Qt's local sockets are part of Qt Network. On a phone the system runs one copy, so nothing is locked there.

A setup file that is opened on a computer (`field-test <file>`, or an open event on a Mac) goes the same way: the request holds its full
path, and the running copy offers it to the import. Each request is a file of its own, so two files that are opened together both
arrive. The shell gets the file through `AppShell.openedFiles`. On a phone the file chooser gives it, together with the files of the
document picker.

## Composition

`apps/app/src/app_root.*` is the composition root. `main.cpp` and the headless tests (`Rig`, `apps/app/tests/viewmodel/support/rig.hpp`)
build the application through the same `app::AppRoot`, so the full-day test runs the wiring the phone runs.

```text
main.cpp                                   Rig (tests)
  QmlBridge(PlatformServices)                FakePlatform (Share and Haptics), FakeClipboard
  ProductionEnvironment (clock, QtScheduler,   TestClock, SequentialIds, FakeDeviceZone, the fixed or the Qt zones
    RandomIds, SystemDeviceZone, Qt zones)
  QtClipboard
  start_sqlite_storage(StoreOptions)         the same, with a RecordingRepository around the repository;
    -> StartedStorage                          RigStore::MEMORY: ManualStorageGateway over MemoryStorage instead
  AppRoot(Environment, AppPlatform, StartedStorage)
```

**Observations and people in the store**. An observation is an entry kind
in the same `entry` table and the same log journal as an error or a note: tables `observation_entry` and
`observation_entry_person` (the people of an entry by id and position, never a name), and the record, kind `observation`, is
written at journal version 3 (`journal_version_for`; an error with details is at 4, every other record stays at 1). The board was called Interactions
before 1.0, and what that build stored stays readable for ever: a record at version 2 with kind `interaction` decodes to the
same entry and encodes back to the same bytes, the database step from 4 to 5 (`rename_interactions_to_observations`)
rebuilds `entry` with the new kind and copies the three `interaction_*` tables into `observation_*`, the setup file reads
`interaction_types` and `interactions_board_enabled` as well as the new keys, and the preference files read their old keys
(`legacy` in the code marks each place). A journal is never rewritten by the update: old records stay above, new ones are
appended below, and an entry edited by this build is written again in the new form. The list of people is a second, small store: `people.jsonl`
beside the database, with its own sequence numbers, CRC and lock, written by `PeopleStore`; the `person` table of the database
is only its cache, which `Recovery::run` makes right at every launch from the journal (counts only in the report:
`people_recovered`, `people_lost`). A people journal that is lost or damaged costs names, never entries: an entry holds the
id, and a person the journal does not know reads "someone". Forget writes the file again without that person's records (to
a new file that replaces the old by a rename) and blanks the table's row; entries keep the id. What the reader of a journal
that shipped before interactions does with a `"v":2` line is what it does with any version it does not know: it counts the
line as unsupported and bad, the accepted run ends before it, and the records after it are kept aside and not applied
(`test_journal_reader.cpp`, T-I2-9). A build that old would therefore read a log only as far as its first interaction, which
is why a downgrade is not supported. The same holds for a `"v":5` line, which this build does not know.

**The store.** `start_sqlite_storage` starts the `ThreadedStorageGateway`. Its factory runs on the storage thread: it makes
the folders, runs `Recovery::run`, opens the `FileJournal`, the `SqliteLogRepository` and the `FileConfigStore`, and hands the
`RecoveryReport` back. This is the one place the GUI thread waits for the store, because Stage 2 puts recovery before the
board appears and the session reads the report once. Everything after it goes through the gateway. A store that cannot be
opened (a newer schema, a file that is not ours) is repository calls that all answer with the reason; nothing is written.

**Order.** `AppRoot` builds, and destroys in the reverse order: the gateway, `SettingsModel` (then `load()`),
`DocumentRegistry`, `PlatformFeedbackSink` (over the bridge's haptics), `LogSession` (then `load()`), `UndoController`, the
follower that keeps the controller on the open document, `BoardModel`, `InteractionBoardModel`, `PeopleModel`, `PeopleAdminModel`, `ErrorPickerModel`, `TimelineModel` (which follows the
open log), `ShareService`, `DayWatcher`, `HistoryModel`, `ErrorCountsModel` and `CsvExportModel`.

**Boards for each location.** `board_layout(configuration, location)` is the one place that decides which types are on the board: a
location in use with a `Location::m_Board` has its own, and every other one has the common board of `ErrorType::m_BoardPosition`.
The Log screen and Other ask for the location of the open log (`location_of`), and Settings for `SettingsModel::boardLocation`.

**Details of an error.** `ErrorType::m_Details` names what to ask for and `ErrorEntry::m_Details` holds the answers, each with a
snapshot of its name, as the entry holds the name of its type. The error is logged first, as every tap is; the sheet of the Log
screen then puts the answers on it with `LogSession::setErrorDetails`, which is an edit. `stored_error_details` makes the one text
that both the journal and `error_entry.details` hold, and an entry with no details is written as it was before version 1.1.

**Counts and CSV.** `ErrorCountsModel` and `CsvExportModel` read a range of dates through `LogRangeReader`, which loads one log
for each storage job, so a tap that is logged during a long read waits for one log at most. The CSV goes to the export folder as a
file of its own and to the share sheet; it does not mark a log as shared.

**Lifetime contract.** A model dies before the documents it observes. The open document is held by `LogSession`, which is
built before every model; an archived log is held by `HistoryModel`, which is built after `UndoController`. `LogSession` tells
its followers "no document" before it lets one go, and the controller stops observing then. `HistoryModel::reviewOpened` and
`reviewClosing` bracket the review document: the root calls `UndoController::observe` and `stop_observing`.

**Connections.** Every `writeFailed` (`LogSession`, `UndoController`, `TimelineModel` and the review timeline, `ShareService`,
`SettingsModel`, and a failed delete in `HistoryModel`) arrives at `AppRoot::writeFailed`, the one place the shell's banner
listens. An undone note goes back to the composer through `LogSession`'s draft. `AppRoot::drain()` is called once from
`aboutToQuit`.

**What QML sees.** The window takes the services as properties, most of them `required`: `session`
(`LogSession`), `undo` (`UndoController`), `board` (`BoardModel`), `picker` (`ErrorPickerModel`), `timeline`
(`TimelineModel`), `history` (`HistoryModel`), `day` (`DayWatcher`), `settings` (`SettingsModel`), `share` (`ShareService`) and
`bridge` (`QmlBridge`), with `appRoot` for `writeFailed`. The pages behind History take `errorCounts`
(`ErrorCountsModel`) and `csvExport` (`CsvExportModel`). The second board adds `interactionBoard` (`InteractionBoardModel`), `people`
(`PeopleModel`), `peopleAdmin` (`PeopleAdminModel`), `boards` (`BoardState`) and `exportPreferences` (`ExportPreferences`); the About
pages, the help and What's New add `about` (`AboutModel`), `help` (`HelpState`) and `whatsNew` (`WhatsNewState`), the Developer page `developer`
(`DeveloperModel`), and the "Log an error" action `logRequests` (`LogRequests`). `AppRoot` has the services, the two models behind
History and the three of the second board as constant properties; `main.cpp` makes the other seven and passes them all as the initial properties of the engine. The engine is declared after the root and the bridge, so QML is destroyed first.

## QML

All QML is in the one module `ErrorJournalingApp`, in three folders: `qml/theme/` (`Theme`, a
`pragma Singleton` with every colour, size, radius, spacing, type role and motion value of `docs/design/tokens.json`, and
`SafeFrame`, the only reader of the safe-area insets, and `Keyboard`, the only reader of the on-screen keyboard), `qml/components/` (one file for each component, which knows no view
model) and `qml/screens/<screen>/` (the only layer that knows the view models). A file in one folder uses a type from
another after `import ErrorJournalingApp`, which a file of the module may do.

The view models reach a screen as `required property` values passed down from the root window, never as context
properties or singletons, so a test creates a screen with whatever it wants to inject and `qmllint` checks the types.
`Theme` takes five inputs from outside, `colourScheme`, `textScale`, `reduceMotion`, `increaseContrast` and `boldText`,
which the shell sets from the bridge (`increaseContrast` swaps in the colours of `colourIncreasedContrast` in
`docs/design/tokens.json`; `boldText` makes every `FontRole` take the next weight up); nothing else in QML reads the platform (`tools/ci/check_qml_platform.py`).

An executable's resources cannot be linked into another executable, so the module is built twice from the same files:
into `ej_app`, and into `ej_ui_tests` together with the stubs. `qml/qml_files.cmake` is the one place that lists the files
(a glob) and marks the singleton, and both `CMakeLists.txt` call it.

**The shell.** `Main.qml` is the window (the colour of the first frame, the title, the required properties from `main.cpp`)
and holds `shell/AppShell.qml`, which is the shell and which the test rig loads, because it loads an item and not a window.
It has four tabs on `TabBar`, and a fifth, Observations, while the second board is on: it is the Log screen again with
`activeBoard` set to `interactions`. Log, Review and Settings each have a `PageStack` for the pages they push (Today's details,
the editors), History has a stack of its own for the Review of a past log, and a tab is made when it is first chosen. One
`SheetHost` for the window carries the Other picker, the help sheet and the new-day alert, so it covers the tab bar; the Log screen's template prompt and
Review's edit sheet are put in its layer. The first-launch screen covers the tabs while `settings.configured` is false, and
`ImportFlow` covers everything. `AppRoot.writeFailed` is one banner at the top (the Log screen shows the failures of its
own models itself), and the Undo toast is the Log screen's, and the shell's for Review. `Theme.textScale`,
`Theme.reduceMotion`, `Theme.increaseContrast` and `Theme.boldText` follow the bridge. The `WindowLayout` singleton takes the
shell's size and gives the layout class: Compact (a phone), Regular (centred columns, an iPad in portrait) or Wide (the board and
the log side by side).

**What's New.** `components/WhatsNewNotes.qml` holds the notes of each version. The `WhatsNewSheet` in the shell shows the new
ones once after an update, when the board can be used and no prompt or import is open. The changelog page, behind the Version
row of About, shows them all. `WhatsNewState` keeps the version seen last in `whats-new.ini` beside the data; without that file
the version is taken to be 1.0.1, and a first launch marks the current version as seen.

**What differs by platform.** `qml/platform/desktop/FileChooser.qml` (Qt's file dialogs) and
`qml/platform/ios/FileChooser.qml` (the document picker and the share sheet, through `SetupFiles`) have the same type name. The
build takes `ios/` for an iOS build and `desktop/` for every other, Android included (`qml_files.cmake`), so no screen asks which
platform it is on. Import and export rows emit `importRequested()` and `exportRequested()`, and the shell answers them with the
chooser. A chosen file goes to `ImportFlow.begin(path, name)`. An export goes to `settings.exportTo(path)` on a desktop; on iOS
`SetupFiles.exportSetup()` writes a temporary file and opens the share sheet.

Windows and Linux have no share sheet for a desktop program. There `ShareDesk` (`src/desktop/`) takes the place of the bridge's
`Share`, and `qml/platform/desktop/SharePanel.qml` asks: copy the text, or save it as a file. Both count as shared, so the screens and
`ShareService` are the same everywhere. A Mac shows the system's share menu (`make_share_menu`), with the same two entries added,
because the menu has none that saves a file.

The keys and the mouse need no question about the platform either: a phone or a tablet with a keyboard has them too. A control that
takes a tap also takes the Tab key, Return and Space, and shows a `FocusRing`. `SwipeRow` opens `RowMenu` on a right click, with the
actions of its swipe. The keys of the whole window are the actions of `qml/shell/ShellKeys.qml`, which only say what was asked for;
`AppShell` answers them. On a Mac `AppMenuBar` shows the same actions in the system's menu bar (`has_menu_bar`).

## Platform code

Platform differences live in `src/platform/<os>/` with the same file names in each directory. In the bridge the files
are `ios/<name>.mm`, `desktop/<name>.cpp` and `android/<name>.cpp`;
`tools/ci/check_platform_layout.py` keeps every directory in step with `ios/`. An `.mm` file (or the JNI code of an
Android file) does only what the system must do (call the API, translate the result to a plain struct); every decision is
portable C++ against the interface and tested with a fake.
`icl_platform_sources(target)` adds the directory that matches the target system (`ej_storage` has `linux`, `macos`,
`windows`, `ios` and `android`); `ej_ios_bridge` uses `src/platform/<ICL_PLATFORM>/` when that directory exists and
`desktop/` otherwise. On
Android a small Java layer in `apps/app/packaging/android/src/` receives what Android delivers to Java and forwards it
to C++. Source files
contain no `#if` on the platform or compiler; the preprocessor check fails the pull request if
one appears. Other directives are counted per file against `tools/preprocessor-baseline.json`,
which can go down but not up.

## Naming

Namespaces, functions and variables use `snake_case`. Types use `PascalCase`. Members use
`m_PascalCase`. Constants and enumerators use `UPPER_SNAKE_CASE`. Braces follow Allman style.
`.clang-format` and `.clang-tidy` enforce this.

## Vendored modules

`cmake/icl/` is a copy of `icl-common-infra/cmake/`. `cmake/icl/SOURCE` records the commit.
CI compares the copy with the commit its workflows pin and fails on a difference. Update with
`python3 tools/ci/sync_cmake.py --infra <checkout of icl-common-infra>`.

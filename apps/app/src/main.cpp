// SPDX-License-Identifier: GPL-3.0-or-later
#include "app_root.hpp"
#include "build_info.hpp"
#include "data_folder.hpp"
#include "error_journaling/build_channel.hpp"
#include "error_journaling/config_exporter.hpp"
#include "error_journaling/config_importer.hpp"
#include "error_journaling/day_prompt.hpp"
#include "error_journaling/launch_tracker.hpp"
#include "error_journaling/lifecycle.hpp"
#include "error_journaling/lifecycle_adapter.hpp"
#include "error_journaling/log_requests.hpp"
#include "error_journaling/open_file_filter.hpp"
#include "error_journaling/platform_services.hpp"
#include "error_journaling/profiling/zones.hpp"
#include "error_journaling/qml_bridge.hpp"
#include "error_journaling/setup_files.hpp"
#include "error_journaling/storage.hpp"
#include "error_journaling/timestamp.hpp"
#include "error_journaling/version.hpp"
#include "profiling/frame_profiler.hpp"
#include "program_arguments.hpp"
#include "qt_clipboard.hpp"
#include "shell_behaviour.hpp"
#include "viewmodel/about_model.hpp"
#include "viewmodel/board_state.hpp"
#include "viewmodel/developer_model.hpp"
#include "viewmodel/export_preferences.hpp"
#include "viewmodel/help_state.hpp"
#include "viewmodel/people_model.hpp"
#include "viewmodel/settings_model.hpp"
#include "viewmodel/shortcut_types.hpp"
#include "viewmodel/whats_new_state.hpp"

#include <QCommandLineOption>
#include <QCommandLineParser>
#include <QCoreApplication>
#include <QDate>
#include <QDesktopServices>
#include <QDir>
#include <QFile>
#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQmlEngine>
#include <QQuickWindow>
#include <QStandardPaths>
#include <filesystem>
#include <memory>
#include <string_view>
#include <utility>

namespace
{

void name_the_program()
{
    QCoreApplication::setApplicationName(QStringLiteral("field-test"));
    QCoreApplication::setApplicationVersion(error_journaling::version_text());
}

/// Whether this is a Debug build, from CMake as a value (apps/app/CMakeLists.txt).
constexpr bool DEBUG_BUILD = EJ_DEBUG_BUILD != 0;

} // namespace

int main(int argc, char* argv[])
{
    // The options are read before there is an application object. One that is made and destroyed here takes Qt's
    // accessibility with it (QCoreApplication's destructor clears the list that Qt Quick has put itself in), and a
    // screen reader then finds an empty window.
    const QCommandLineOption smoke_test{QStringLiteral("smoke-test"),
                                        QStringLiteral("Exit after the first frame has been shown.")};
    const QCommandLineOption data_dir{QStringLiteral("data-dir"),
                                      QStringLiteral("Keep the data in this folder instead of the app's own."),
                                      QStringLiteral("folder")};
    // What a computer leaves to the application and a phone does not. It has the data folder from here to the end, so
    // it is made first and goes last.
    const std::unique_ptr<ej::app::ShellBehaviour> shell = ej::app::make_shell_behaviour();
    QString data_path;
    {
        name_the_program();
        QCommandLineParser parser;
        parser.setApplicationDescription(QStringLiteral("Field Test"));
        parser.addHelpOption();
        parser.addVersionOption();
        parser.addOption(smoke_test);
        parser.addOption(data_dir);
        // Windows and Linux start the program with the setup file that the person opened; a Mac and a phone send an
        // event.
        parser.addPositionalArgument(QStringLiteral("file"), QStringLiteral("A setup file to import."),
                                     QStringLiteral("[file]"));
        const bool understood = parser.parse(ej::app::program_arguments(argc, argv));
        if (!understood || parser.isSet(QStringLiteral("help")) || parser.isSet(QStringLiteral("help-all")) ||
            parser.isSet(QStringLiteral("version")))
        {
            // These need no window system, so an application that has none deals with them. It ends the program.
            const QCoreApplication core(argc, argv);
            parser.process(core);
        }
        data_path = parser.isSet(data_dir) ? parser.value(data_dir) : ej::app::default_data_folder();
        // Before anything touches the data or the temporary files, which a copy that is running may be using.
        if (const auto exit_code = shell->claim(data_path, parser.positionalArguments().value(0)))
        {
            return *exit_code;
        }
    }

    // An error that the Lock Screen widget asks for arrives as an address. The handler is set before the application is
    // made, because the address that starts the application can come as soon as the window scene connects.
    ej::bridge::LogRequests log_requests;
    QDesktopServices::setUrlHandler(QLatin1String(ej::bridge::LogRequests::URL_SCHEME), &log_requests, "openUrl");

    const QGuiApplication app(argc, argv);
    name_the_program();
    // The desktop entry of the Linux package, which gives the window its name and icon there. Nothing reads it
    // elsewhere.
    QGuiApplication::setDesktopFileName(QStringLiteral("com.iainchesworthlabs.fieldtest"));
    QCommandLineParser parser;
    parser.addOption(smoke_test);
    parser.addOption(data_dir);
    parser.parse(QCoreApplication::arguments());

    // The profiler, before anything worth measuring (docs/profiling.md). Not in the smoke test, which opens no port.
    const ej::bridge::BuildChannel channel =
        DEBUG_BUILD ? ej::bridge::BuildChannel::DEBUG : ej::bridge::build_channel();
    const ej::viewmodel::DeveloperSettings developer_settings(
        QDir(data_path).filePath(QStringLiteral("developer.ini")));
    if (!parser.isSet(smoke_test) &&
        ej::viewmodel::start_profiler_at_launch(ej::viewmodel::program_profiler(), channel, developer_settings))
    {
        // The GPU's time of each frame: the scene graph reads this when it makes its first window.
        qputenv("QSG_RHI_PROFILE", "1");
    }
    EJ_PROFILE_THREAD("main");
    ej::viewmodel::DeveloperModel developer(channel, developer_settings);

    // What Qt does not cover on an iPhone: the share sheet and the haptics. The bridge owns them for QML (the Stage 0
    // spike controls); the services use the same two objects, which stay where they are when the bridge takes them.
    ej::bridge::PlatformServices services = ej::bridge::make_platform_services();
    shell->adapt(services);
    ej::bridge::Share& share_sheet = *services.m_Share;
    ej::bridge::Haptics& haptics = *services.m_Haptics;
    // The marks the exit gate is measured by (NFR-04). The tracker reports the launch once, when the board is usable.
    ej::bridge::LaunchTracker launch(*services.m_PerfMarks);
    launch.process_started();
    // A file the system opens in the application (AirDrop, Files) arrives as an event, possibly before anything can
    // import it: the filter holds it until the importer is ready. What an earlier import left behind is removed now.
    ej::bridge::PerfMarks& marks = *services.m_PerfMarks;
    ej::bridge::DocumentPicker& document_picker = *services.m_DocumentPicker;
    ej::bridge::BackgroundTasks& background_tasks = *services.m_BackgroundTasks;
    ej::bridge::WindowLimits& window_limits = *services.m_WindowLimits;
    ej::bridge::Shortcuts& shortcuts = *services.m_Shortcuts;
    ej::bridge::OpenFileFilter open_files([&marks](std::string_view line) { marks.log(line); });
    QCoreApplication::instance()->installEventFilter(&open_files);
    const QString temporary_path = QStandardPaths::writableLocation(QStandardPaths::TempLocation);
    // The Inbox in Documents is the system's on a phone and the person's on a computer, where it is left alone.
    const bool opened_copies = shell->opened_files_are_copies();
    ej::bridge::purge_import_leftovers(
        opened_copies ? QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation) : QString(),
        temporary_path);
    ej::bridge::QmlBridge platform_bridge(std::move(services));
    // M1 of the exit gate, readable on the phone (the timing readout) as well as in the log.
    launch.set_usable_handler([&platform_bridge](double ms) { platform_bridge.set_launch_ms(ms); });
    const bool share_available = share_sheet.available();

    // The composition root (Stage 3, 3.11): the store is opened and recovered, and the services are built and wired.
    // Declared before the engine, so the engine and the QML objects that use the models are destroyed first.
    ej::app::QtClipboard clipboard;
    ej::app::ProductionEnvironment production;
    ej::app::StoreOptions store;
    store.m_Clock = &production.clock();
    store.m_Root = std::filesystem::path(data_path.toStdU16String());
    // How text that leaves the device is written: the level of a person's name and the label of an interaction line
    // (Stage 14, 3.6). Its own small file beside the data, outside the store. The list of people joins the environment
    // when the store of people is opened (`Environment::m_People`).
    ej::viewmodel::ExportPreferences export_preferences(
        QDir(data_path).filePath(QStringLiteral("export-preferences.ini")));
    ej::viewmodel::Environment environment = production.environment();
    environment.m_ExportPreferences = &export_preferences;
    ej::viewmodel::PersonNamesForwarder person_names;
    environment.m_People = &person_names;
    ej::app::AppRoot root(environment,
                          ej::app::AppPlatform{share_sheet, haptics, clipboard, share_available,
                                               ej::bridge::export_directory(temporary_path)},
                          ej::app::start_sqlite_storage(store));
    person_names.set(root.people());
    // What the application does when it goes inactive and comes back (NOTE-03, DAY-01): flush the note draft and finish
    // the writes in flight inside a background task, and run the day check on becoming active once the store is ready.
    // Connected before the drain below, so the flush at quit comes first.
    ej::bridge::LifecycleActions lifecycle_actions;
    lifecycle_actions.flush_draft = [&root] { root.session()->flushDraft(); };
    lifecycle_actions.drain = [&root] { root.drain(); };
    lifecycle_actions.check_day = [&root] { root.day()->check(); };
    lifecycle_actions.set_application_active = [&platform_bridge, &developer](bool active)
    {
        platform_bridge.setApplicationActive(active);
        developer.set_application_active(active);
    };
    lifecycle_actions.log = [&marks](std::string_view line) { marks.log(line); };
    ej::bridge::LifecycleCoordinator lifecycle(std::move(lifecycle_actions), background_tasks);
    ej::bridge::LifecycleAdapter lifecycle_adapter(
        *QCoreApplication::instance(), [&lifecycle](ej::bridge::LifecycleEvent event) { lifecycle.on_event(event); });
    // Every queued write is finished once, on the GUI thread, before the program ends.
    QObject::connect(&app, &QCoreApplication::aboutToQuit, &root, [&root] { root.drain(); });

    // Setup files: a file from the open-file event or the picker goes to the settings model, which reads and checks it;
    // on a phone the importer deletes the file when the model has answered, whatever the answer. The export writes a
    // temporary file and shares it. The Settings screens call these in Stage 4; until then only a file opened in the
    // application reaches them.
    ej::viewmodel::SettingsModel& settings = *root.settings();
    // The "Log an error" action: the error types it offers, and what it asks for.
    const ej::viewmodel::ShortcutTypes shortcut_types(settings, shortcuts);
    shortcuts.set_request_handler([&log_requests](const std::string& type_id)
                                  { log_requests.request(QString::fromStdString(type_id)); });
    // The importer hands a file to the shell (SetupFiles::fileReady), which asks for confirmation and then calls
    // settings.loadImport; the importer deletes a copy when the model has answered.
    ej::bridge::SetupFiles* setup_files_ptr = nullptr;
    ej::bridge::ConfigImporter importer([&setup_files_ptr](const QString& path) { setup_files_ptr->offer(path); },
                                        opened_copies ? ej::bridge::ImportedFiles::COPIES
                                                      : ej::bridge::ImportedFiles::ORIGINALS);
    QObject::connect(&settings, &ej::viewmodel::SettingsModel::importPrepared, &importer,
                     [&importer] { importer.load_finished(); });
    QObject::connect(&settings, &ej::viewmodel::SettingsModel::importFailed, &importer,
                     [&importer] { importer.load_finished(); });
    QObject::connect(&open_files, &ej::bridge::OpenFileFilter::fileOpened, &importer,
                     [&importer](const QString& path) { importer.import_file(path); });
    QObject::connect(&importer, &ej::bridge::ConfigImporter::idle, &open_files,
                     [&open_files] { open_files.handled(); });
    ej::bridge::ConfigExporter exporter(
        ej::bridge::export_directory(temporary_path), [&settings](const QString& path) { settings.exportTo(path); },
        [&platform_bridge](const QString& path) { platform_bridge.shareTemporaryFile(path); });
    QObject::connect(&settings, &ej::viewmodel::SettingsModel::exportFinished, &exporter,
                     [&exporter](bool ok, const QString& message) { exporter.export_finished(ok, message); });
    ej::bridge::SetupFiles setup_files(importer, document_picker, exporter);
    setup_files_ptr = &setup_files;
    qmlRegisterSingletonInstance("ErrorJournalingApp", 1, 0, "SetupFiles", &setup_files);

    // The About pages (PRF-12): the facts of this build, which the build wrote (tools/licences/build_info.py), and the
    // third-party notices it generated from the real link line (tools/licences/notices.py, the resource below). The
    // notices are read when the About pages are first opened and not before, so they cost the launch nothing.
    const auto backend = error_journaling::storage::backend_name();
    const ej::app::BuildInfo build = ej::app::generated_build_info();
    const auto from_view = [](std::string_view text)
    { return QString::fromUtf8(text.data(), static_cast<qsizetype>(text.size())); };
    ej::viewmodel::AboutFacts about_facts;
    about_facts.m_Name = QStringLiteral("Field Test");
    about_facts.m_Version = error_journaling::version_text();
    about_facts.m_BuildNumber = from_view(build.m_BuildNumber);
    about_facts.m_Commit = from_view(build.m_Commit);
    about_facts.m_Dirty = build.m_Dirty;
    about_facts.m_Ref = from_view(build.m_Ref);
    about_facts.m_BuildDate = from_view(build.m_BuildDate);
    about_facts.m_Platform = shell->platform_name();
    about_facts.m_Storage = from_view(std::string_view(backend.data(), backend.size()));
    about_facts.m_QtVersion = QString::fromLatin1(qVersion());
    about_facts.m_SourceUrl = from_view(build.m_SourceUrl);
    ej::viewmodel::AboutModel about(std::move(about_facts),
                                    []
                                    {
                                        QFile notices(QStringLiteral(":/about/third-party-notices.json"));
                                        return notices.open(QIODevice::ReadOnly) ? notices.readAll() : QByteArray();
                                    });

    // What the in-app help remembers: whether the first-run tip was closed, and on which days it was shown. Its own
    // small file beside the data, outside the store (Stage 10, 10.6).
    ej::viewmodel::HelpState help(QDir(data_path).filePath(QStringLiteral("help-state.ini")),
                                  [] { return QDate::currentDate(); });

    // Which version's What's New was seen, so that an update shows it once. Its own small file beside the data, outside
    // the store.
    ej::viewmodel::WhatsNewState whats_new(QDir(data_path).filePath(QStringLiteral("whats-new.ini")),
                                           error_journaling::version_text());

    // Which boards there are (the optional second board is on in a new install, and as it was after an update) and
    // which was used last. Its own small file beside the data, outside the store (Stage 14, I-5).
    ej::viewmodel::BoardState boards(QDir(data_path).filePath(QStringLiteral("board-state.ini")));

    QQmlApplicationEngine engine;
    QQmlEngine::setObjectOwnership(&about, QQmlEngine::CppOwnership);
    QQmlEngine::setObjectOwnership(&developer, QQmlEngine::CppOwnership);
    QQmlEngine::setObjectOwnership(&help, QQmlEngine::CppOwnership);
    QQmlEngine::setObjectOwnership(&whats_new, QQmlEngine::CppOwnership);
    QQmlEngine::setObjectOwnership(&boards, QQmlEngine::CppOwnership);
    QQmlEngine::setObjectOwnership(&log_requests, QQmlEngine::CppOwnership);
    QQmlEngine::setObjectOwnership(&export_preferences, QQmlEngine::CppOwnership);
    // The root owns the models; QML must never delete one.
    QObject* const models[] = {
        root.session(), root.undo(),         root.board(),     root.picker(), root.timeline(),
        root.history(), root.day(),          root.settings(),  root.share(),  root.interaction_board(),
        root.people(),  root.error_counts(), root.csv_export()};
    for (QObject* model : models)
    {
        QQmlEngine::setObjectOwnership(model, QQmlEngine::CppOwnership);
    }
    QObject::connect(
        &engine, &QQmlApplicationEngine::objectCreationFailed, &app, [] { QCoreApplication::exit(1); },
        Qt::QueuedConnection);
    // The window reads the models as required properties (Stage 4, decision 3), and the root itself for its one
    // write-failed signal, which the shell shows as a banner.
    QVariantMap window_contents({{QStringLiteral("bridge"), QVariant::fromValue(&platform_bridge)},
                                 {QStringLiteral("session"), QVariant::fromValue(root.session())},
                                 {QStringLiteral("undo"), QVariant::fromValue(root.undo())},
                                 {QStringLiteral("board"), QVariant::fromValue(root.board())},
                                 {QStringLiteral("picker"), QVariant::fromValue(root.picker())},
                                 {QStringLiteral("timeline"), QVariant::fromValue(root.timeline())},
                                 {QStringLiteral("history"), QVariant::fromValue(root.history())},
                                 {QStringLiteral("day"), QVariant::fromValue(root.day())},
                                 {QStringLiteral("settings"), QVariant::fromValue(root.settings())},
                                 {QStringLiteral("share"), QVariant::fromValue(root.share())},
                                 {QStringLiteral("appRoot"), QVariant::fromValue(&root)},
                                 {QStringLiteral("about"), QVariant::fromValue(&about)},
                                 {QStringLiteral("developer"), QVariant::fromValue(&developer)},
                                 {QStringLiteral("help"), QVariant::fromValue(&help)},
                                 {QStringLiteral("whatsNew"), QVariant::fromValue(&whats_new)},
                                 {QStringLiteral("boards"), QVariant::fromValue(&boards)},
                                 {QStringLiteral("logRequests"), QVariant::fromValue(&log_requests)},
                                 {QStringLiteral("exportPreferences"), QVariant::fromValue(&export_preferences)},
                                 {QStringLiteral("interactionBoard"), QVariant::fromValue(root.interaction_board())},
                                 {QStringLiteral("errorCounts"), QVariant::fromValue(root.error_counts())},
                                 {QStringLiteral("csvExport"), QVariant::fromValue(root.csv_export())},
                                 {QStringLiteral("people"), QVariant::fromValue(root.people())},
                                 {QStringLiteral("peopleAdmin"), QVariant::fromValue(root.people_admin())}});
    window_contents.insert(shell->window_properties(setup_files));
    engine.setInitialProperties(window_contents);
    // The shell says when the 12 tiles accept taps (the Log tab is shown and the session has loaded).
    QObject::connect(&platform_bridge, &ej::bridge::QmlBridge::boardEnabled, &platform_bridge,
                     [&launch] { launch.board_enabled(); });
    {
        EJ_PROFILE_ZONE("app: load qml");
        engine.loadFromModule("ErrorJournalingApp", "Main");
    }
    launch.qml_loaded();
    // The importer can take a file now; one that launched the application cold is delivered here.
    open_files.ready();
    // Recovery has finished: the store was opened above, before the window was made.
    launch.storage_ready();
    // The store was opened and recovered above: a day check that was waiting for it runs now. Qt may not send Active
    // for the launch itself (the state was already Active when the adapter connected), so the first one is sent here;
    // the check is idempotent, so a second one from Qt raises no second prompt.
    lifecycle.storage_ready();
    if (QGuiApplication::applicationState() == Qt::ApplicationActive)
    {
        lifecycle.on_event(ej::bridge::LifecycleEvent::BECAME_ACTIVE);
    }
    {
        const auto roots = engine.rootObjects();
        if (auto* window = roots.isEmpty() ? nullptr : qobject_cast<QQuickWindow*>(roots.first()))
        {
            ej::app::profile_frames(*window);
            QObject::connect(window, &QQuickWindow::frameSwapped, &platform_bridge,
                             [&launch] { launch.frame_swapped(); });
            // The window declares the smallest size it is laid out for (Main.qml); a desktop honours that itself, and
            // iPadOS is told, now and each time the application becomes active (a window scene can connect after the
            // start).
            const auto forward_minimum = [&window_limits, window]
            { window_limits.set_minimum_size(window->minimumWidth(), window->minimumHeight()); };
            forward_minimum();
            ej::app::ShellActions shell_actions;
            shell_actions.flush = [&root]
            {
                root.session()->flushDraft();
                root.drain();
            };
            shell_actions.check_day = [&root] { root.day()->check(); };
            shell_actions.today = [&production]
            {
                const ej::viewmodel::Environment now = production.environment();
                const auto date = ej::local_date(ej::Timestamp{now.m_Clock.now(), now.m_Zone.current()}, now.m_Zones);
                return date ? QDate(static_cast<int>(date->year()),
                                    static_cast<int>(static_cast<unsigned>(date->month())),
                                    static_cast<int>(static_cast<unsigned>(date->day())))
                            : QDate();
            };
            shell_actions.open_file = [&importer](const QString& path) { importer.import_file(path); };
            shell->attach(*window, std::move(shell_actions));
            QObject::connect(&app, &QGuiApplication::applicationStateChanged, window,
                             [forward_minimum](Qt::ApplicationState state)
                             {
                                 if (state == Qt::ApplicationActive)
                                 {
                                     forward_minimum();
                                 }
                             });
        }
    }

    if (parser.isSet(smoke_test))
    {
        const auto roots = engine.rootObjects();
        auto* window = roots.isEmpty() ? nullptr : qobject_cast<QQuickWindow*>(roots.first());
        if (window == nullptr)
        {
            return 1;
        }
        // A screen reader starts from here. Without it the window is empty for one, and no test of a screen shows that.
        if (window->accessibleRoot() == nullptr)
        {
            qCritical("The window gives nothing to a screen reader.");
            return 1;
        }
        QObject::connect(window, &QQuickWindow::frameSwapped, &app, [] { QCoreApplication::quit(); });
    }

    return QGuiApplication::exec();
}

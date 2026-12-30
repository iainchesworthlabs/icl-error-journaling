// SPDX-License-Identifier: GPL-3.0-or-later
// The app shell: the whole app, driven through the screens. The services are the ones
// `app::AppRoot` builds for the phone, over the in-memory store and the fake clock and platform (Stage 3's `Rig`), and
// the shell is the item that `Main.qml` holds, so what is tested here is what runs on the phone short of the window
// itself. The bridge is a small QObject with the names of the QmlBridge; its haptics go into the same EventLog as the
// commits, so the order of the feedback is the order of the log. The file chooser is a stub: a real dialog waits for a
// person.
//
// Cases: app.no_services_missing, app.first_frame, app.first_launch, app.import, app.navigation, app.sheets,
// app.new_day, app.history, app.flow, app.settings, app.export, app.messages, app.theme, app.hooks, app.timing,
// app.accessibility, app.requests, and the second board of Stage 14 (package I-5): shell.five_tabs, shell.last_board,
// shell.default_off, shell.toggle, shell.title_strip_swipe and shell.board_area.
//
// The project and Stage 3 headers come before the Qt Quick ones, because the core headers define a name that the
// Windows headers behind Qt Quick define as a macro. clang-format would sort them the other way, so it is switched off.
// clang-format off
#include "error_journaling/log_requests.hpp"
#include "support/fake_profiler.hpp"
#include "support/rig.hpp"
#include "viewmodel/board_model.hpp"
#include "viewmodel/day_watcher.hpp"
#include "viewmodel/log_session.hpp"
#include "viewmodel/settings_model.hpp"
#include "viewmodel/undo_controller.hpp"

#include "about_support.hpp"
#include "rig/ui_checks.hpp"
#include "rig/ui_rig.hpp"
// clang-format on

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>

#include <QAbstractItemModel>
#include <QByteArray>
#include <QColor>
#include <QFile>
#include <QFont>
#include <QHash>
#include <QMetaObject>
#include <QObject>
#include <QPointF>
#include <QQmlComponent>
#include <QQmlEngine>
#include <QQuickItem>
#include <QQuickWindow>
#include <QSignalSpy>
#include <QSize>
#include <QSizeF>
#include <QString>
#include <QUrl>
#include <QVariant>
#include <QVariantMap>
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <memory>
#include <utility>
#include <vector>

using namespace ej;
using namespace ej::test;
using namespace ej::ui;
using namespace std::chrono_literals;

namespace
{

constexpr auto MODULE = "ErrorJournalingApp";
constexpr int LOG_TAB = 0;
constexpr int REVIEW_TAB = 1;
constexpr int HISTORY_TAB = 2;
constexpr int SETTINGS_TAB = 3;

/// The part of the bridge the shell and the screens call, with the names of `QmlBridge`: the haptics go through the
/// rig's `FakePlatform`, which writes them into the event log; the accessibility settings are properties a test
/// changes.
class FakeBridge : public QObject
{
    Q_OBJECT
    Q_PROPERTY(double textScale READ text_scale WRITE set_text_scale NOTIFY textScaleChanged)
    Q_PROPERTY(bool reduceMotion READ reduce_motion WRITE set_reduce_motion NOTIFY reduceMotionChanged)
    Q_PROPERTY(bool increaseContrast READ increase_contrast WRITE set_increase_contrast NOTIFY increaseContrastChanged)
    Q_PROPERTY(bool boldText READ bold_text WRITE set_bold_text NOTIFY boldTextChanged)
    Q_PROPERTY(QString timingSummary READ timing_summary NOTIFY timingChanged)

public:
    explicit FakeBridge(FakePlatform& platform) : m_Platform(platform) {}

    /// The window (Main.qml) reports the launch here.
    Q_INVOKABLE void reportBoardEnabled() {}

    [[nodiscard]] double text_scale() const
    {
        return m_TextScale;
    }
    void set_text_scale(double scale)
    {
        m_TextScale = scale;
        emit textScaleChanged();
    }
    [[nodiscard]] bool reduce_motion() const
    {
        return m_ReduceMotion;
    }
    void set_reduce_motion(bool reduce)
    {
        m_ReduceMotion = reduce;
        emit reduceMotionChanged();
    }

    [[nodiscard]] bool increase_contrast() const
    {
        return m_IncreaseContrast;
    }
    void set_increase_contrast(bool on)
    {
        m_IncreaseContrast = on;
        emit increaseContrastChanged();
    }
    [[nodiscard]] bool bold_text() const
    {
        return m_BoldText;
    }
    void set_bold_text(bool on)
    {
        m_BoldText = on;
        emit boldTextChanged();
    }

    [[nodiscard]] QString timing_summary() const
    {
        return QStringLiteral("launch 812 ms; tap 41 ms (last of 12), median 38 ms, worst 77 ms");
    }

    Q_INVOKABLE void prepareHaptics()
    {
        m_Platform.prepare();
    }
    Q_INVOKABLE void setBoardVisible(bool visible)
    {
        m_Visible.push_back(visible);
    }
    Q_INVOKABLE void setApplicationActive(bool active)
    {
        m_Active.push_back(active);
    }
    Q_INVOKABLE void hapticImpact(double /*pressTimestamp*/ = 0)
    {
        m_Platform.fire(FakePlatform::haptic_kind::IMPACT);
    }
    Q_INVOKABLE void hapticSuccess()
    {
        m_Platform.fire(FakePlatform::haptic_kind::SUCCESS);
    }

    std::vector<bool> m_Visible;
    std::vector<bool> m_Active;

signals:
    void textScaleChanged();
    void reduceMotionChanged();
    void increaseContrastChanged();
    void boldTextChanged();
    void timingChanged();

private:
    FakePlatform& m_Platform;
    double m_TextScale = 1.0;
    bool m_ReduceMotion = false;
    bool m_IncreaseContrast = false;
    bool m_BoldText = false;
};

/// The signals of `SetupFiles` that the shell listens to on a computer.
class OpenedFiles : public QObject
{
    Q_OBJECT

signals:
    void fileReady(const QString& path, const QString& displayName);
    void failed(const QString& message);
};

/// The calls of `ShareDesk` that the share sheet of a computer makes.
class FakeDesk : public QObject
{
    Q_OBJECT

public:
    Q_INVOKABLE void copy()
    {
        m_Calls.append(QStringLiteral("copy"));
    }
    Q_INVOKABLE void saveTo(const QUrl& place)
    {
        m_Calls.append(QStringLiteral("save ") + place.fileName());
    }
    Q_INVOKABLE void cancel()
    {
        m_Calls.append(QStringLiteral("cancel"));
    }

    QStringList m_Calls;

signals:
    void asked(bool isText, const QString& fileName);
};

QVariant role_of(const QAbstractItemModel& model, int row, const char* role)
{
    const QHash<int, QByteArray> names = model.roleNames();
    for (auto it = names.begin(); it != names.end(); ++it)
    {
        if (it.value() == role)
        {
            return model.data(model.index(row, 0), it.key());
        }
    }
    return {};
}

int row_with_label(const QAbstractItemModel& model, const QString& label, const char* role = "label")
{
    for (int row = 0; row < model.rowCount(); ++row)
    {
        if (role_of(model, row, role).toString() == label)
        {
            return row;
        }
    }
    return -1;
}

/// The application as the phone has it: the services over the fakes, the shell on top, and a file chooser that shows no
/// dialog. `configured` false is a first launch.
struct App
{
    explicit App(bool configured = true, bool load_shell = true)
        : services(RigStore::MEMORY), bridge(services.platform())
    {
        if (configured)
        {
            services.import_sample_configuration();
        }
        ui.on_advance([this](std::chrono::milliseconds by) { services.advance(by); });
        ui.on_settle([this] { services.settle(); });
        QQmlComponent component(&ui.engine(), MODULE, "UiStubFileChooser");
        chooser.reset(component.create());
        REQUIRE(chooser != nullptr);
        QQmlComponent opener_component(&ui.engine(), MODULE, "UiStubUrlOpener");
        url_opener.reset(opener_component.create());
        REQUIRE(url_opener != nullptr);
        if (load_shell)
        {
            load();
        }
    }

    App(const App&) = delete;
    App& operator=(const App&) = delete;

    [[nodiscard]] QVariantMap properties()
    {
        const auto object = [](QObject& value) { return QVariant::fromValue<QObject*>(&value); };
        auto& root = services.root();
        QVariantMap given{{QStringLiteral("session"), object(*root.session())},
                          {QStringLiteral("undo"), object(*root.undo())},
                          {QStringLiteral("board"), object(*root.board())},
                          {QStringLiteral("picker"), object(*root.picker())},
                          {QStringLiteral("timeline"), object(*root.timeline())},
                          {QStringLiteral("history"), object(*root.history())},
                          {QStringLiteral("day"), object(*root.day())},
                          {QStringLiteral("settings"), object(*root.settings())},
                          {QStringLiteral("share"), object(*root.share())},
                          {QStringLiteral("appRoot"), object(root)},
                          {QStringLiteral("bridge"), object(bridge)},
                          {QStringLiteral("fileChooser"), object(*chooser)},
                          {QStringLiteral("urlOpener"), object(*url_opener)},
                          {QStringLiteral("about"), object(about)}};
        given.insert(QStringLiteral("logRequests"), object(requests));
        if (help != nullptr)
        {
            given.insert(QStringLiteral("help"), object(*help));
        }
        if (whats_new != nullptr)
        {
            given.insert(QStringLiteral("whatsNew"), object(*whats_new));
        }
        if (boards != nullptr)
        {
            given.insert(QStringLiteral("boards"), object(*boards));
            given.insert(QStringLiteral("interactionBoard"), object(*interaction_board));
            given.insert(QStringLiteral("exportPreferences"), object(*export_preferences));
        }
        return given;
    }

    /// What the in-app help remembers (Stage 10, 10.6), given to the shell for the first-run tip. Call it before
    /// `load()`.
    void with_help()
    {
        QQmlComponent component(&ui.engine(), MODULE, "UiStubHelpState");
        help.reset(component.create());
        REQUIRE(help != nullptr);
    }

    /// Which version's What's New was seen, given to the shell. `fresh` is an update: the notes are new to the person.
    /// Call it before `load()`.
    void with_whats_new(bool fresh)
    {
        QQmlComponent component(&ui.engine(), MODULE, "UiStubWhatsNewState");
        whats_new.reset(component.create());
        REQUIRE(whats_new != nullptr);
        whats_new->setProperty("fresh", fresh);
    }

    /// Settings, About, Version. The About row is at the end of the list: it scrolls there, as the person does.
    void open_changelog()
    {
        choose_tab(SETTINGS_TAB);
        QQuickItem* flickable = need(QStringLiteral("settingsFlickable"));
        flickable->setProperty("contentY", flickable->property("contentHeight").toDouble() - flickable->height());
        ui.layout();
        tap(QStringLiteral("settingsAboutRow"));
        play();
        tap(QStringLiteral("aboutVersion"));
        play();
    }

    [[nodiscard]] bool whats_new_open()
    {
        return need(QStringLiteral("whatsNewSheet"))->property("isOpen").toBool();
    }

    /// The state of the boards (BoardState) and the stand-in model of the Interactions board, given to the shell: the
    /// second board is `enabled`, and the app was last on `last`. Call it before `load()`.
    void with_boards(bool enabled, const QString& last = QStringLiteral("errors"))
    {
        QQmlComponent component(&ui.engine(), MODULE, "UiStubBoardState");
        boards.reset(component.create());
        REQUIRE(boards != nullptr);
        boards->setProperty("interactionsEnabled", enabled);
        boards->setProperty("lastBoard", last);
        QQmlComponent model_component(&ui.engine(), MODULE, "UiStubInteractionBoard");
        interaction_board.reset(model_component.create());
        REQUIRE(interaction_board != nullptr);
        QQmlComponent export_component(&ui.engine(), MODULE, "UiStubExportPreferences");
        export_preferences.reset(export_component.create());
        REQUIRE(export_preferences != nullptr);
    }

    void load(const QVariantMap& without = {})
    {
        QVariantMap given = properties();
        for (auto it = without.begin(); it != without.end(); ++it)
        {
            given.remove(it.key());
        }
        shell = ui.load(QStringLiteral("AppShell"), given);
        INFO(ui.errors().toStdString());
        REQUIRE(shell != nullptr);
        ui.settle();
        ui.advance(50ms);
    }

    /// The first item with this objectName under the shell, which must be there.
    [[nodiscard]] QQuickItem* need(const QString& name)
    {
        QQuickItem* item = ui.find_item(name);
        INFO(name.toStdString());
        REQUIRE(item != nullptr);
        return item;
    }

    /// Whether the item exists and is shown, which for an item in a stack means that its page is the one in view.
    [[nodiscard]] bool shown(const QString& name)
    {
        QQuickItem* item = ui.find_item(name);
        return item != nullptr && item->isVisible() && item->width() > 0;
    }

    void tap(const QString& name)
    {
        ui.tap(need(name));
        ui.advance(16ms);
    }

    /// Lets the transition of a page or a sheet finish.
    void play()
    {
        ui.advance(500ms);
    }

    /// Lets the shell take the requests from outside the app, and the store save what it logged for them.
    void serve_requests()
    {
        ui.settle();
        play();
        ui.settle();
        play();
    }

    void choose_tab(int tab)
    {
        static const char* const NAMES[] = {"tabLog", "tabReview", "tabHistory", "tabSettings"};
        tap(QString::fromLatin1(NAMES[tab]));
        play();
    }

    /// Taps the tab with this object name (tabLog, tabInteractions, ...).
    void choose_tab_named(const QString& name)
    {
        tap(name);
        play();
    }

    [[nodiscard]] int current_tab()
    {
        return need(QStringLiteral("shellTabBar"))->property("currentIndex").toInt();
    }

    /// The tile of the board that shows this label.
    [[nodiscard]] QString tile(const QString& label)
    {
        const int row = row_with_label(*services.root().board(), label);
        REQUIRE(row >= 0);
        return QStringLiteral("tile%1").arg(row);
    }

    [[nodiscard]] int count_of(const QString& label)
    {
        const int row = row_with_label(*services.root().board(), label);
        return row < 0 ? -1 : role_of(*services.root().board(), row, "count").toInt();
    }

    [[nodiscard]] QObject& stub() const
    {
        return *chooser;
    }

    /// A file the person could choose, in the store the rig reads files from (the fake of the in-memory kind).
    void add_file(const std::string& path, const std::string& text)
    {
        services.memory().config().add_file(path, text);
    }

    /// The sample configuration of the repository, as the file a person is given.
    [[nodiscard]] static std::string sample_setup()
    {
        QFile file(QStringLiteral(EJ_SAMPLE_CONFIG));
        REQUIRE(file.open(QIODevice::ReadOnly));
        return file.readAll().toStdString();
    }

    /// Chooses a file in the stub chooser, as the person does in the dialog.
    void choose_to_open(const QString& path, const QString& name)
    {
        REQUIRE(QMetaObject::invokeMethod(chooser.get(), "openChosen", Q_ARG(QString, path), Q_ARG(QString, name)));
        ui.settle();
        play();
    }

    void choose_to_save(const QString& path)
    {
        REQUIRE(QMetaObject::invokeMethod(chooser.get(), "saveChosen", Q_ARG(QString, path)));
        ui.settle();
        play();
    }

    /// Fills the header that the header screen has its own tests for, so that the log has all five fields.
    void fill_header()
    {
        auto& session = services.session();
        REQUIRE(session.correctHeader(QStringLiteral("unit_number"), QStringLiteral("27")));
        auto& locations = *services.root().settings()->locations();
        const int row = row_with_label(locations, QStringLiteral("North Site"), "name");
        REQUIRE(row >= 0);
        REQUIRE(session.correctHeader(QStringLiteral("location"), role_of(locations, row, "locationId").toString()));
        REQUIRE(session.correctVersion(QStringLiteral("1.4.2"), QStringLiteral("a1b2c3d")));
        ui.settle();
    }

    Rig services;
    FakeBridge bridge;
    ej::bridge::LogRequests requests;
    ej::viewmodel::AboutModel about{ej::test::about_facts(), [] { return ej::test::about_notices(); }};
    UiRig ui;
    std::unique_ptr<QObject> chooser;
    std::unique_ptr<QObject> url_opener;
    std::unique_ptr<QObject> help;
    std::unique_ptr<QObject> whats_new;
    std::unique_ptr<QObject> boards;
    std::unique_ptr<QObject> export_preferences;
    std::unique_ptr<QObject> interaction_board;
    QQuickItem* shell = nullptr;
};

/// The objectName of the item's parent, empty when there is none.
QString parent_name(const QQuickItem* item)
{
    return item != nullptr && item->parentItem() != nullptr ? item->parentItem()->objectName() : QString();
}

/// The index in the event log of the first event of this kind after `from`; -1 when there is none.
int first_after(EventLog& log, EventKind kind, std::size_t from)
{
    const auto events = log.events();
    for (std::size_t i = from; i < events.size(); ++i)
    {
        if (events[i].m_Kind == kind)
        {
            return static_cast<int>(i);
        }
    }
    return -1;
}

} // namespace

TEST_CASE("app.no_services_missing: the shell is made with every required property, and fails loudly without one",
          "[ui][app]")
{
    {
        App app;
        CHECK(app.shell != nullptr);
    }
    // (A missing `picker` is left out: Qt's SortFilterProxyModel crashes on an undefined source while the Other picker
    // is being made, before the required property is reported. The property is declared required in the same way.)
    for (const char* missing :
         {"session", "undo", "board", "timeline", "history", "day", "settings", "share", "appRoot", "bridge"})
    {
        CAPTURE(missing);
        App app(true, false);
        QVariantMap given = app.properties();
        given.remove(QString::fromLatin1(missing));
        CHECK(app.ui.load(QStringLiteral("AppShell"), given) == nullptr);
        CHECK(app.ui.errors().contains(QString::fromLatin1(missing)));
    }
}

TEST_CASE("app.window: a phone's window reaches under the system bars, and a computer's title bar is the system's",
          "[ui][app]")
{
    App app(true, false);
    QVariantMap given = app.properties();
    // The shell makes these two itself; the window has no such properties.
    given.remove(QStringLiteral("fileChooser"));
    given.remove(QStringLiteral("urlOpener"));
    for (const bool computer : {false, true})
    {
        CAPTURE(computer);
        given.insert(QStringLiteral("computer"), computer);
        QQmlComponent component(&app.ui.engine(), MODULE, "Main");
        const std::unique_ptr<QObject> made(component.createWithInitialProperties(given));
        const auto* window = qobject_cast<QQuickWindow*>(made.get());
        INFO(component.errorString().toStdString());
        REQUIRE(window != nullptr);
        CHECK(window->flags().testFlag(Qt::ExpandedClientAreaHint) != computer);
    }
}

TEST_CASE("app.first_frame: the Log screen is the first page and nothing else has been built", "[ui][app]")
{
    App app;

    CHECK(app.shown(QStringLiteral("logScreen")));
    CHECK(app.shown(QStringLiteral("shellTabBar")));
    CHECK(app.ui.find_item(QStringLiteral("reviewScreen")) == nullptr);
    CHECK(app.ui.find_item(QStringLiteral("settingsScreen")) == nullptr);
    CHECK(app.ui.find_item(QStringLiteral("historyScreen")) == nullptr);
    CHECK(app.need(QStringLiteral("firstLaunch"))->childItems().isEmpty());
    // The haptic policy was told that the board is on screen.
    REQUIRE_FALSE(app.bridge.m_Visible.empty());
    CHECK(app.bridge.m_Visible.back());
}

TEST_CASE("app.first_launch: with no setup the first-launch screen covers the tabs until a setup file is imported",
          "[ui][app]")
{
    App app(false);
    REQUIRE_FALSE(app.services.root().settings()->configured());

    CHECK(app.shown(QStringLiteral("importCard")));
    CHECK(app.shown(QStringLiteral("manualCard")));
    CHECK_FALSE(app.shown(QStringLiteral("shellTabBar")));
    CHECK_FALSE(app.shown(QStringLiteral("logScreen")));

    // The import card asks the chooser for a file, once.
    app.tap(QStringLiteral("importCard"));
    CHECK(app.stub().property("opens").toInt() == 1);

    // The chosen file is read and the confirmation shows what it holds, over the first-launch screen.
    app.add_file("sample-config.json", App::sample_setup());
    app.choose_to_open(QStringLiteral("sample-config.json"), QStringLiteral("sample-config.json"));
    CHECK(app.shown(QStringLiteral("importConfirm")));
    CHECK_FALSE(app.services.root().settings()->configured());

    app.tap(QStringLiteral("replaceButton"));
    app.ui.settle();
    app.play();

    CHECK(app.services.root().settings()->configured());
    CHECK_FALSE(app.shown(QStringLiteral("importConfirm")));
    CHECK_FALSE(app.shown(QStringLiteral("importCard")));
    // The tap on the confirmation did not reach the import card, which is in the same place under it.
    CHECK(app.stub().property("opens").toInt() == 1);
    CHECK(app.shown(QStringLiteral("shellTabBar")));
    CHECK(app.shown(QStringLiteral("logScreen")));
    // The board shows the imported setup.
    CHECK(app.services.root().board()->rowCount() == 12);
    CHECK(row_with_label(*app.services.root().board(), QStringLiteral("Wrong Response")) >= 0);
}

TEST_CASE("app.import: a file that cannot be read shows the core's messages and \"Choose another file\" asks again",
          "[ui][app]")
{
    App app;
    app.add_file("broken.json", "{ this is not a setup file");
    app.choose_tab(SETTINGS_TAB);
    app.choose_to_open(QStringLiteral("broken.json"), QStringLiteral("broken.json"));
    CHECK(app.shown(QStringLiteral("importErrors")));
    CHECK_FALSE(app.shown(QStringLiteral("importConfirm")));
    // The setup is as it was.
    CHECK(app.services.root().board()->rowCount() == 12);

    REQUIRE(QMetaObject::invokeMethod(app.need(QStringLiteral("importErrors")), "chooseAnotherRequested"));
    app.play();
    CHECK_FALSE(app.shown(QStringLiteral("importErrors")));
    CHECK(app.stub().property("opens").toInt() == 1);
}

TEST_CASE("app.opened_file: a setup file that the system opens on a computer is confirmed as a chosen one is, and one "
          "that cannot be used says why",
          "[ui][app]")
{
    App app;
    OpenedFiles opened;
    REQUIRE(app.shell->setProperty("openedFiles", QVariant::fromValue<QObject*>(&opened)));
    app.add_file("sample-config.json", App::sample_setup());

    emit opened.fileReady(QStringLiteral("sample-config.json"), QStringLiteral("team.ejconfig"));
    app.ui.settle();
    app.play();
    CHECK(app.shown(QStringLiteral("importConfirm")));
    CHECK(app.need(QStringLiteral("importConfirm"))->property("fileName").toString() ==
          QStringLiteral("team.ejconfig"));
    // The file chooser had no part in it.
    CHECK(app.stub().property("opens").toInt() == 0);
    app.tap(QStringLiteral("cancelButton"));
    app.play();
    CHECK_FALSE(app.shown(QStringLiteral("importConfirm")));

    app.choose_tab(REVIEW_TAB);
    emit opened.failed(QStringLiteral("The file could not be read."));
    app.ui.advance(50ms);
    CHECK(app.need(QStringLiteral("writeFailedBanner"))->property("message").toString() ==
          QStringLiteral("The file could not be read."));
    CHECK(app.shown(QStringLiteral("writeFailedBanner")));
}

TEST_CASE(
    "app.share_sheet: on a computer without a share sheet a text can be copied, and a sheet that is closed cancels",
    "[ui][app]")
{
    App app;
    FakeDesk desk;
    REQUIRE(app.shell->setProperty("shareDesk", QVariant::fromValue<QObject*>(&desk)));
    CHECK_FALSE(app.shown(QStringLiteral("shareSheetCopy")));

    emit desk.asked(true, QStringLiteral("field-test-2026-11-07.txt"));
    app.play();
    CHECK(app.shown(QStringLiteral("shareSheetCopy")));
    CHECK(app.shown(QStringLiteral("shareSheetSave")));
    CHECK(desk.m_Calls.isEmpty());
    app.tap(QStringLiteral("shareSheetCopy"));
    app.play();
    CHECK(desk.m_Calls == QStringList{QStringLiteral("copy")});
    CHECK_FALSE(app.shown(QStringLiteral("shareSheetCopy")));

    emit desk.asked(true, QStringLiteral("field-test-2026-11-07.txt"));
    app.play();
    REQUIRE(QMetaObject::invokeMethod(app.need(QStringLiteral("shareSheet")), "close"));
    app.play();
    CHECK(desk.m_Calls == QStringList{QStringLiteral("copy"), QStringLiteral("cancel")});
}

TEST_CASE("app.navigation: each tab shows its screen, a tab that is tapped again goes back to its first page, and the "
          "state of a tab is kept",
          "[ui][app]")
{
    App app;
    app.fill_header();
    CHECK(app.shown(QStringLiteral("logScreen")));

    app.choose_tab(REVIEW_TAB);
    CHECK(app.current_tab() == REVIEW_TAB);
    CHECK(app.shown(QStringLiteral("reviewScreen")));
    CHECK_FALSE(app.shown(QStringLiteral("logScreen")));
    // The Log screen told the haptic policy that the board went away.
    CHECK_FALSE(app.bridge.m_Visible.back());

    app.choose_tab(HISTORY_TAB);
    CHECK(app.shown(QStringLiteral("historyScreen")));
    CHECK_FALSE(app.shown(QStringLiteral("reviewScreen")));

    app.choose_tab(SETTINGS_TAB);
    CHECK(app.shown(QStringLiteral("settingsScreen")));
    CHECK(app.shown(QStringLiteral("settingsTester")));

    // The Settings tab pushes the editors on its own stack, and a second tap on the tab pops them.
    app.tap(QStringLiteral("settingsErrorTypes"));
    app.play();
    CHECK(app.shown(QStringLiteral("addRow")));
    CHECK_FALSE(app.shown(QStringLiteral("settingsTester")));
    CHECK(app.shown(QStringLiteral("shellTabBar")));
    app.choose_tab(SETTINGS_TAB);
    CHECK_FALSE(app.shown(QStringLiteral("addRow")));
    CHECK(app.shown(QStringLiteral("settingsTester")));

    // The editors are pages too: the list rows of Locations and the note templates open the same way, and their own
    // "back" returns to Settings.
    app.tap(QStringLiteral("settingsLocations"));
    app.play();
    CHECK_FALSE(app.shown(QStringLiteral("settingsTester")));
    REQUIRE(QMetaObject::invokeMethod(app.need(QStringLiteral("settingsScreen")), "popPage"));
    app.play();
    CHECK(app.shown(QStringLiteral("settingsTester")));
    app.tap(QStringLiteral("settingsTemplates"));
    app.play();
    CHECK_FALSE(app.shown(QStringLiteral("settingsTester")));
    app.choose_tab(SETTINGS_TAB);
    CHECK(app.shown(QStringLiteral("settingsTester")));

    // Back on Log, the screen is where it was left.
    app.choose_tab(LOG_TAB);
    CHECK(app.shown(QStringLiteral("logScreen")));
    CHECK(app.bridge.m_Visible.back());
}

TEST_CASE("app.developer: the shell tells the profiler which screen shows", "[ui][app][developer]")
{
    FakeProfiler profiler;
    viewmodel::DeveloperModel developer(bridge::BuildChannel::RELEASE, viewmodel::DeveloperSettings(),
                                        profiler.hooks());
    App app;
    app.shell->setProperty("developer", QVariant::fromValue(static_cast<QObject*>(&developer)));
    CHECK(developer.screen() == "log");
    app.choose_tab(REVIEW_TAB);
    CHECK(developer.screen() == "review");
    app.choose_tab(HISTORY_TAB);
    CHECK(developer.screen() == "history");
    app.choose_tab(SETTINGS_TAB);
    CHECK(developer.screen() == "settings");
}

TEST_CASE("app.sheets: Today's details covers the tab bar and closes on \"Start logging\", Other opens the picker over "
          "the tab bar, and a row of Review opens Edit over it",
          "[ui][app]")
{
    App app;

    // The header card opens Today's details, which has no tab bar (the design draws none).
    app.tap(QStringLiteral("logHeaderCard"));
    app.play();
    CHECK(app.shown(QStringLiteral("headerScreen")));
    CHECK_FALSE(app.shown(QStringLiteral("shellTabBar")));
    CHECK_FALSE(app.shown(QStringLiteral("logScreen")));
    CHECK_FALSE(app.bridge.m_Visible.back());
    app.tap(QStringLiteral("headerStart"));
    app.play();
    CHECK_FALSE(app.shown(QStringLiteral("headerScreen")));
    CHECK(app.shown(QStringLiteral("shellTabBar")));
    CHECK(app.shown(QStringLiteral("logScreen")));
    CHECK(app.bridge.m_Visible.back());

    // The Other tile opens the picker in the window's layer, which covers the tab bar, and records nothing.
    const int before = app.services.root().board()->rowCount();
    REQUIRE(before == 12);
    app.tap(QStringLiteral("tile11"));
    app.play();
    QQuickItem* picker = app.need(QStringLiteral("otherPicker"));
    CHECK(picker->property("isOpen").toBool());
    CHECK(parent_name(picker) == QStringLiteral("sheetHostLayer"));
    CHECK(app.services.session().live_entry_count() == 0);
    // While it is open the screen below is disabled.
    CHECK_FALSE(app.need(QStringLiteral("shellTabs"))->isEnabled());
    REQUIRE(QMetaObject::invokeMethod(picker, "close"));
    app.play();
    CHECK(app.need(QStringLiteral("shellTabs"))->isEnabled());

    // A type picked there that asks for a detail has the Log screen ask for it once the entry is in the log.
    const QString asking = role_of(*app.services.root().board(), 0, "typeId").toString();
    REQUIRE(
        app.services.settings().updateErrorType(asking, QStringLiteral("Wrong Response"), {}, {"Expected"}).isEmpty());
    app.services.settle();
    app.tap(QStringLiteral("tile11"));
    app.play();
    REQUIRE(QMetaObject::invokeMethod(picker, "pick", Q_ARG(QString, asking)));
    app.services.settle();
    app.play();
    CHECK_FALSE(picker->property("isOpen").toBool());
    QQuickItem* details = app.need(QStringLiteral("logErrorDetails"));
    CHECK(details->property("isOpen").toBool());
    CHECK(app.services.session().live_entry_count() == 1);
    REQUIRE(QMetaObject::invokeMethod(details, "close"));
    app.play();

    // A row of Review opens Edit, a sheet of the window's layer.
    app.fill_header();
    REQUIRE(app.services.tap(role_of(*app.services.root().board(), 0, "typeId").toString()));
    app.ui.settle();
    app.choose_tab(REVIEW_TAB);
    QQuickItem* row = app.need(QStringLiteral("reviewSwipe"));
    app.ui.tap(row);
    app.play();
    QQuickItem* editor = app.need(QStringLiteral("editSheet"));
    CHECK(editor->property("isOpen").toBool());
    CHECK(parent_name(editor) == QStringLiteral("sheetHostLayer"));
    CHECK_FALSE(app.need(QStringLiteral("shellTabs"))->isEnabled());
    REQUIRE(QMetaObject::invokeMethod(editor, "close"));
    app.play();
    CHECK(app.need(QStringLiteral("shellTabs"))->isEnabled());
}

TEST_CASE(
    "app.settings_sheets: the type picker and the name sheet of Settings cover the tab bar, which is off under them",
    "[ui][app]")
{
    App app;
    app.choose_tab(SETTINGS_TAB);
    QQuickItem* settings = app.need(QStringLiteral("settingsScreen"));
    QQuickItem* tab_bar = app.need(QStringLiteral("shellTabBar"));
    const double window_bottom = app.shell->mapToScene(QPointF(0, app.shell->height())).y();
    const auto bottom_of = [](const QQuickItem* item) { return item->mapToScene(QPointF(0, item->height())).y(); };

    // The picker of a tile is in the window's layer, reaches the foot of the window and turns the tab bar off.
    REQUIRE(QMetaObject::invokeMethod(settings, "addTypeAt", Q_ARG(int, 1)));
    app.play();
    QQuickItem* picker = app.need(QStringLiteral("settingsTypePicker"));
    CHECK(picker->property("isOpen").toBool());
    CHECK(parent_name(picker) == QStringLiteral("sheetHostLayer"));
    CHECK(bottom_of(picker) == window_bottom);
    CHECK_FALSE(tab_bar->isEnabled());

    // So is the name sheet that "New error type…" opens over it.
    app.tap(QStringLiteral("settingsPickerNewType"));
    app.play();
    QQuickItem* name_sheet = app.need(QStringLiteral("settingsNewType"));
    CHECK(name_sheet->property("isOpen").toBool());
    CHECK(parent_name(name_sheet) == QStringLiteral("sheetHostLayer"));
    CHECK(bottom_of(name_sheet) == window_bottom);
    CHECK_FALSE(tab_bar->isEnabled());

    REQUIRE(QMetaObject::invokeMethod(name_sheet, "close"));
    app.play();
    CHECK(tab_bar->isEnabled());
}

TEST_CASE("app.flow: log taps with the haptic first, a note, undo, Review, Edit, Share, Settings and back", "[ui][app]")
{
    App app;
    auto& events = app.services.events();
    auto& session = app.services.session();
    auto& undo = *app.services.root().undo();
    REQUIRE(session.state() == viewmodel::LogSession::State::OPEN);

    // Today's details, filled by the person with the header screen's own tests behind it, then closed.
    app.tap(QStringLiteral("logHeaderCard"));
    app.play();
    app.fill_header();
    app.tap(QStringLiteral("headerStart"));
    app.play();
    CHECK(session.missing_fields().isEmpty());

    // A double-tap: the impact haptic fires at the touch of the second tap, before the entry is committed; the count
    // and the toast follow it. The first tap logs nothing.
    events.clear();
    app.services.go_to(7, 10, 5);
    const QString mute = app.tile(QStringLiteral("Stopped Responding"));
    app.ui.tap(app.need(mute));
    CHECK(events.count(EventKind::HAPTIC, "impact") == 0);
    const int finger = app.ui.press(app.need(mute));
    // The haptic has fired and the entry has been asked for, and nothing has been committed.
    CHECK(events.count(EventKind::HAPTIC, "impact") == 1);
    CHECK(events.count(EventKind::COMMIT) == 0);
    app.ui.release(finger);
    app.ui.settle();
    const int haptic = static_cast<int>(events.first_index(EventKind::HAPTIC, "impact").value_or(-1));
    const int commit = first_after(events, EventKind::COMMIT, 0);
    REQUIRE(haptic >= 0);
    REQUIRE(commit >= 0);
    CHECK(haptic < commit);
    CHECK(events.count(EventKind::HAPTIC, "impact") == 1);
    CHECK(app.count_of(QStringLiteral("Stopped Responding")) == 1);
    CHECK(undo.active());
    app.ui.advance(400ms); // the toast, and the window of the double-tap runs out
    CHECK(app.shown(QStringLiteral("logToast")));
    CHECK(app.need(QStringLiteral("logLastBar"))->isVisible());

    // A second double-tap on the tile is "x2" on the same toast, with one more haptic first.
    app.services.go_to(7, 10, 5, 1);
    app.ui.tap(app.need(mute));
    app.ui.tap(app.need(mute));
    app.ui.settle();
    CHECK(app.count_of(QStringLiteral("Stopped Responding")) == 2);
    CHECK(undo.repeat_count() == 2);
    CHECK(events.count(EventKind::HAPTIC, "impact") == 2);

    // Undo from the toast takes the last tap back, and the toast closes.
    app.tap(QStringLiteral("toastUndo"));
    app.ui.settle();
    app.play();
    CHECK(app.count_of(QStringLiteral("Stopped Responding")) == 1);

    // A note: type it, Add; the success haptic follows the commit, the field clears.
    events.clear();
    app.services.go_to(7, 10, 30, 5);
    app.ui.tap(app.need(QStringLiteral("noteInput")));
    app.ui.type(QStringLiteral("Caller asked for the next step"));
    app.ui.advance(16ms);
    CHECK(session.draft() == QStringLiteral("Caller asked for the next step"));
    app.tap(QStringLiteral("addButton"));
    app.ui.settle();
    CHECK(events.count(EventKind::HAPTIC, "success") == 1);
    CHECK(session.draft().isEmpty());
    CHECK(first_after(events, EventKind::HAPTIC, 0) > first_after(events, EventKind::COMMIT, 0));
    // The note's toast: Undo gives the text back to the composer.
    app.play();
    app.tap(QStringLiteral("toastUndo"));
    app.ui.settle();
    app.play();
    CHECK(session.draft() == QStringLiteral("Caller asked for the next step"));
    app.services.go_to(7, 10, 31, 0);
    app.tap(QStringLiteral("addButton"));
    app.ui.settle();
    app.services.advance(6s);
    app.ui.advance(300ms);

    // The "Last" bar opens Review on its tab.
    app.tap(QStringLiteral("logLastBar"));
    app.play();
    CHECK(app.current_tab() == REVIEW_TAB);
    CHECK(app.shown(QStringLiteral("reviewScreen")));
    CHECK(app.ui.find_items(QStringLiteral("reviewRow")).size() == 2);
    CHECK(app.need(QStringLiteral("reviewSwipe"))->isVisible());

    // A row opens Edit; the type page and the note are the sheet's own, so Cancel leaves the log as it was.
    app.ui.tap(app.need(QStringLiteral("reviewSwipe")));
    app.play();
    CHECK(app.need(QStringLiteral("editSheet"))->property("isOpen").toBool());
    // Delete from the sheet: the entry goes after the commit and the shell's toast offers Undo.
    app.tap(QStringLiteral("editDelete"));
    app.ui.settle();
    app.play();
    CHECK(session.live_entry_count() == 1);
    CHECK(undo.active());
    CHECK(app.shown(QStringLiteral("reviewToast")));
    CHECK_FALSE(app.shown(QStringLiteral("logToast")));
    app.ui.tap(app.ui.find_item(QStringLiteral("toastUndo"), app.need(QStringLiteral("reviewToast"))));
    app.ui.settle();
    app.play();
    CHECK(app.ui.find_items(QStringLiteral("reviewRow")).size() == 2);

    // Share: the sheet of the platform opens with the log as the export words it, and Review says so.
    app.tap(QStringLiteral("reviewShare"));
    app.ui.settle();
    app.play();
    CHECK(app.services.platform().sheets_presented() == 1);
    REQUIRE_FALSE(app.services.platform().shared_texts().empty());
    CHECK(app.services.platform().shared_texts().front().find("Stopped Responding") != std::string::npos);

    // Settings, and back to Log.
    app.choose_tab(SETTINGS_TAB);
    CHECK(app.shown(QStringLiteral("settingsScreen")));
    app.choose_tab(LOG_TAB);
    CHECK(app.shown(QStringLiteral("logScreen")));
    CHECK(app.count_of(QStringLiteral("Stopped Responding")) == 1);
}

TEST_CASE(
    "app.new_day: the new-day alert covers the app, shares first on request, starts the new log, and History lists the "
    "old one",
    "[ui][app]")
{
    App app;
    app.fill_header();
    REQUIRE(app.services.tap(role_of(*app.services.root().board(), 0, "typeId").toString()));
    app.ui.settle();
    app.choose_tab(HISTORY_TAB);
    CHECK(app.shown(QStringLiteral("historyScreen")));
    CHECK_FALSE(app.shown(QStringLiteral("historyRow")));
    app.choose_tab(LOG_TAB);
    CHECK_FALSE(app.need(QStringLiteral("newDay"))->property("isOpen").toBool());

    // Midnight passes with the log open: the alert is up, over the tab bar, and the app under it is unavailable.
    app.services.go_to(8, 8, 5);
    app.services.day().check();
    app.ui.settle();
    app.play();
    QQuickItem* alert = app.need(QStringLiteral("newDay"));
    REQUIRE(alert->property("isOpen").toBool());
    CHECK(parent_name(alert) == QStringLiteral("sheetHostLayer"));
    CHECK_FALSE(app.need(QStringLiteral("shellTabs"))->isEnabled());
    CHECK(app.services.day().prompt_visible());

    // "Share first" shares the log and leaves the alert up, without the warning and the button.
    QQuickItem* const alternate = app.ui.find_item(QStringLiteral("alertAlternate"), alert);
    REQUIRE(alternate != nullptr);
    CHECK(alternate->isVisible());
    app.ui.tap(alternate);
    app.ui.settle();
    app.play();
    CHECK(app.services.platform().sheets_presented() == 1);
    CHECK(alert->property("isOpen").toBool());
    CHECK_FALSE(app.services.day().unshared());

    // "Start a new log" archives the open one and the alert goes.
    app.ui.tap(app.ui.find_item(QStringLiteral("alertConfirm"), alert));
    app.ui.settle();
    app.play();
    CHECK_FALSE(app.services.day().prompt_visible());
    CHECK_FALSE(alert->property("isOpen").toBool());
    CHECK(app.need(QStringLiteral("shellTabs"))->isEnabled());

    // History reads its list when the tab is chosen: the old log is in it.
    app.choose_tab(HISTORY_TAB);
    app.ui.settle();
    app.play();
    CHECK(app.ui.find_items(QStringLiteral("historyRow")).size() == 1);
    CHECK_FALSE(app.shown(QStringLiteral("logScreen")));
}

TEST_CASE(
    "app.history: a row opens the past log on the tab's own stack, its toast is the shell's, and the tab going away "
    "closes it",
    "[ui][app]")
{
    App app;
    app.fill_header();
    REQUIRE(app.services.tap(role_of(*app.services.root().board(), 0, "typeId").toString()));
    app.ui.settle();
    app.services.go_to(8, 8, 5);
    app.services.day().check();
    app.ui.settle();
    REQUIRE(app.services.day().acceptNewLog());
    app.ui.settle();
    app.play();

    app.choose_tab(HISTORY_TAB);
    app.ui.settle();
    app.play();
    REQUIRE(app.ui.find_items(QStringLiteral("historyRow")).size() == 1);
    app.ui.tap(app.need(QStringLiteral("historySwipe")));
    app.ui.settle();
    app.play();
    QQuickItem* history = app.need(QStringLiteral("historyScreen"));
    CHECK(history->property("reviewShown").toBool());
    CHECK(app.shown(QStringLiteral("reviewList")));
    CHECK(app.shown(QStringLiteral("shellTabBar")));

    // Another tab, and the log is let go; coming back shows the list.
    app.choose_tab(SETTINGS_TAB);
    CHECK_FALSE(history->property("reviewShown").toBool());
    app.choose_tab(HISTORY_TAB);
    app.ui.settle();
    app.play();
    CHECK_FALSE(history->property("reviewShown").toBool());
    CHECK(app.shown(QStringLiteral("historyRow")));
}

TEST_CASE("app.settings: the import and export rows go through the chooser to the importer and the exporter",
          "[ui][app]")
{
    App app;
    app.choose_tab(SETTINGS_TAB);

    // The list has the unit prefix and totals rows now (F4), so the row is reached by scrolling to the end.
    QQuickItem* list = app.need(QStringLiteral("settingsFlickable"));
    list->setProperty("contentY", qMax(0.0, list->property("contentHeight").toDouble() - list->height()));
    app.ui.advance(50ms);

    // Export: the row asks the chooser for a place, offering the name of a setup file, and the chosen path is written.
    app.tap(QStringLiteral("settingsImportExport"));
    app.play();
    app.tap(QStringLiteral("settingsExport"));
    CHECK(app.stub().property("saves").toInt() == 1);
    CHECK(app.stub().property("suggestedName").toString() == QStringLiteral("field-test-setup.ejconfig"));
    const QString target = QStringLiteral("exports/field-test-setup.ejconfig");
    app.choose_to_save(target);
    const auto& files = app.services.memory().config().files();
    REQUIRE(files.contains(target.toStdString()));
    CHECK(files.at(target.toStdString()).find("Wrong Response") != std::string::npos);

    // Import: the row asks for a file; the chosen file is read, the confirmation covers the tab bar, and Cancel changes
    // nothing.
    app.tap(QStringLiteral("settingsImport"));
    CHECK(app.stub().property("opens").toInt() == 1);
    app.choose_to_open(target, QStringLiteral("field-test-setup.ejconfig"));
    CHECK(app.shown(QStringLiteral("importConfirm")));
    CHECK_FALSE(app.need(QStringLiteral("shellTabs"))->isEnabled());
    app.tap(QStringLiteral("cancelButton"));
    app.ui.settle();
    app.play();
    CHECK_FALSE(app.shown(QStringLiteral("importConfirm")));
    CHECK(app.need(QStringLiteral("shellTabs"))->isEnabled());
    CHECK(app.services.root().board()->rowCount() == 12);
}

TEST_CASE("app.requests: an error that a shortcut or the widget asks for is logged as its tile does, with Undo",
          "[ui][app]")
{
    App app;
    const QString label = QStringLiteral("Wrong Response");
    const int row = row_with_label(*app.services.root().board(), label);
    REQUIRE(row >= 0);
    const QString id = role_of(*app.services.root().board(), row, "typeId").toString();
    app.choose_tab(SETTINGS_TAB);

    const std::size_t from = app.services.events().events().size();
    app.requests.request(id);
    app.serve_requests();
    CHECK(app.requests.next().isEmpty());
    CHECK(app.count_of(label) == 1);
    CHECK(app.current_tab() == LOG_TAB);
    CHECK(app.services.root().undo()->active());
    const int haptic = first_after(app.services.events(), EventKind::HAPTIC, from);
    const int commit = first_after(app.services.events(), EventKind::COMMIT, from);
    CHECK(haptic >= 0);
    CHECK(commit > haptic);

    // The widget has the name. Two requests in a row are two errors.
    app.requests.openUrl(QUrl(QStringLiteral("fieldtest://log?type=wrong%20response")));
    app.requests.request(id);
    app.serve_requests();
    CHECK(app.count_of(label) == 3);

    // An error type that is not in Settings: nothing is logged, and the banner says why.
    app.requests.request(QStringLiteral("Wrong"));
    app.serve_requests();
    CHECK(app.count_of(label) == 3);
    REQUIRE(app.shown(QStringLiteral("logWriteFailedBanner")));
    CHECK(app.need(QStringLiteral("logWriteFailedBanner"))
              ->property("message")
              .toString()
              .contains(QStringLiteral("not in Settings")));
}

TEST_CASE("app.requests: a request waits for the new-day question, and is logged in the log that was selected",
          "[ui][app]")
{
    const bool start_new = GENERATE(true, false);
    CAPTURE(start_new);
    App app;
    const QString label = QStringLiteral("Wrong Response");
    app.services.go_to(8, 8, 5);

    app.requests.request(label);
    app.serve_requests();
    REQUIRE(app.services.day().prompt_visible());
    CHECK(app.count_of(label) == 0);
    CHECK(app.requests.next() == label);

    if (start_new)
    {
        REQUIRE(app.services.day().acceptNewLog());
    }
    else
    {
        app.services.day().keepOpen();
    }
    app.serve_requests();
    CHECK_FALSE(app.services.day().prompt_visible());
    CHECK(app.count_of(label) == 1);
    CHECK(app.requests.next().isEmpty());
}

TEST_CASE("app.requests: the request that started the app is logged once it has loaded, and none is kept for a first "
          "setup",
          "[ui][app]")
{
    SECTION("the app is set up")
    {
        App app(true, false);
        app.requests.request(QStringLiteral("Wrong Response"));
        app.load();
        app.serve_requests();
        CHECK(app.count_of(QStringLiteral("Wrong Response")) == 1);
    }
    SECTION("first launch")
    {
        App app(false, false);
        app.requests.request(QStringLiteral("Wrong Response"));
        app.load();
        app.serve_requests();
        CHECK(app.requests.next().isEmpty());
    }
}

TEST_CASE("app.messages: a failed write is one banner, except on the Log screen, which has its own", "[ui][app]")
{
    App app;
    auto fail = [&app](const QString& message)
    {
        REQUIRE(QMetaObject::invokeMethod(&app.services.root(), "writeFailed", Q_ARG(QString, QStringLiteral("test")),
                                          Q_ARG(QString, message)));
        app.ui.advance(50ms);
    };

    // On the Log screen the screen shows the failures of its own models, and the shell adds nothing.
    fail(QStringLiteral("The disk is full."));
    CHECK_FALSE(app.shown(QStringLiteral("writeFailedBanner")));

    app.choose_tab(REVIEW_TAB);
    fail(QStringLiteral("The disk is full."));
    CHECK(app.shown(QStringLiteral("writeFailedBanner")));
    // The banner is on top of the page, in the safe area.
    CHECK(app.ui.geometry(app.need(QStringLiteral("writeFailedBanner"))).top() >= 0);
    // Closed, it goes; a second failure brings it back with the new words.
    REQUIRE(QMetaObject::invokeMethod(app.need(QStringLiteral("writeFailedBanner")), "closeRequested"));
    app.ui.advance(50ms);
    CHECK_FALSE(app.shown(QStringLiteral("writeFailedBanner")));
    fail(QStringLiteral("The log could not be saved."));
    CHECK(app.shown(QStringLiteral("writeFailedBanner")));
    CHECK(app.need(QStringLiteral("writeFailedBanner"))->property("message").toString() ==
          QStringLiteral("The log could not be saved."));
}

TEST_CASE("app.theme: Dynamic Type, Reduce Motion, Increase Contrast and Bold Text reach the theme from the bridge",
          "[ui][app]")
{
    App app;
    QObject* theme = app.ui.theme();
    REQUIRE(theme != nullptr);
    CHECK(theme->property("textScale").toDouble() == 1.0);
    CHECK_FALSE(theme->property("reduceMotion").toBool());
    CHECK_FALSE(theme->property("increaseContrast").toBool());
    CHECK_FALSE(theme->property("boldText").toBool());

    app.bridge.set_text_scale(1.3);
    app.bridge.set_reduce_motion(true);
    app.bridge.set_increase_contrast(true);
    app.bridge.set_bold_text(true);
    app.ui.advance(16ms);
    CHECK(theme->property("textScale").toDouble() == 1.3);
    CHECK(theme->property("reduceMotion").toBool());
    CHECK(theme->property("increaseContrast").toBool());
    CHECK(theme->property("boldText").toBool());

    // The colours and the weights follow at run time, with no restart.
    const QColor strong =
        app.ui.theme()->property("colour").value<QObject*>()->property("textSecondary").value<QColor>();
    CHECK(strong != QColor(QStringLiteral("#5A6B78")));

    app.bridge.set_text_scale(1.0);
    app.bridge.set_reduce_motion(false);
    app.bridge.set_increase_contrast(false);
    app.bridge.set_bold_text(false);
    app.ui.advance(16ms);
    CHECK(theme->property("textScale").toDouble() == 1.0);
    CHECK_FALSE(theme->property("reduceMotion").toBool());
    CHECK_FALSE(theme->property("increaseContrast").toBool());
    CHECK_FALSE(theme->property("boldText").toBool());
    CHECK(theme->property("colour").value<QObject*>()->property("textSecondary").value<QColor>() ==
          QColor(QStringLiteral("#5A6B78")));
}

TEST_CASE("app.window_layout: the shell tells WindowLayout its size, so the class follows the window", "[ui][app]")
{
    App app;
    QObject* layout = app.ui.window_layout();
    REQUIRE(layout != nullptr);
    CHECK(layout->property("windowWidth").toDouble() == 402);
    CHECK(layout->property("compact").toBool());

    // The window and the shell change size as a rotation does. The rig is not told, so the class can only come from the
    // shell's binding.
    const auto resize = [&app](QSize size)
    {
        app.ui.window().resize(size);
        app.shell->setSize(QSizeF(size));
        app.ui.advance(16ms);
    };
    resize(QSize(1180, 820));
    CHECK(layout->property("windowWidth").toDouble() == 1180);
    CHECK(layout->property("windowHeight").toDouble() == 820);
    CHECK(layout->property("wide").toBool());
    resize(QSize(820, 1180));
    CHECK(layout->property("regular").toBool());
    resize(QSize(402, 874));
    CHECK(layout->property("compact").toBool());
}

TEST_CASE("app.hooks: the shell leaves Stage 5 the board-enabled state", "[ui][app]")
{
    App app;
    QQuickItem* shell = app.shell;
    CHECK(shell->property("boardEnabled").toBool());

    app.choose_tab(SETTINGS_TAB);
    CHECK_FALSE(shell->property("boardEnabled").toBool());
    app.choose_tab(LOG_TAB);
    CHECK(shell->property("boardEnabled").toBool());
}

TEST_CASE("app.timing: five taps on the first heading of the changelog show the timing line, and five more hide it",
          "[ui][app]")
{
    App app(true, false);
    app.with_whats_new(false);
    app.load();
    app.choose_tab(SETTINGS_TAB);

    // The Settings list has no version line at its foot: the build facts are on the About page.
    CHECK_FALSE(app.shown(QStringLiteral("settingsVersionCaption")));
    CHECK_FALSE(app.shown(QStringLiteral("settingsTiming")));

    app.open_changelog();
    QQuickItem* version = app.ui.find_items(QStringLiteral("releaseVersion")).front();
    CHECK_FALSE(app.shown(QStringLiteral("settingsTiming")));

    // Four taps do nothing; the fifth shows the line the bridge gives, which is the one the gate is read from.
    for (int i = 0; i < 4; ++i)
    {
        app.ui.tap(version);
    }
    CHECK_FALSE(app.shown(QStringLiteral("settingsTiming")));
    app.ui.tap(version);
    app.ui.advance(16ms);
    REQUIRE(app.shown(QStringLiteral("settingsTiming")));
    CHECK(app.need(QStringLiteral("settingsTiming"))->property("text").toString() ==
          QStringLiteral("launch 812 ms; tap 41 ms (last of 12), median 38 ms, worst 77 ms"));
    expect_clean(check_names(app.ui));

    // Five more hide it again.
    for (int i = 0; i < 5; ++i)
    {
        app.ui.tap(version);
    }
    app.ui.advance(16ms);
    CHECK_FALSE(app.shown(QStringLiteral("settingsTiming")));
}

TEST_CASE("app.about: the shell opens the source address through the opener it was given, once", "[ui][app]")
{
    App app;
    app.choose_tab(SETTINGS_TAB);
    QQuickItem* flickable = app.need(QStringLiteral("settingsFlickable"));
    flickable->setProperty("contentY", flickable->property("contentHeight").toDouble() - flickable->height());
    app.ui.layout();
    app.tap(QStringLiteral("settingsAboutRow"));
    app.play();
    QQuickItem* flick = app.need(QStringLiteral("settingsFlickable"));
    QQuickItem* link = app.need(QStringLiteral("aboutSourceLink"));
    auto* content = flick->property("contentItem").value<QQuickItem*>();
    REQUIRE(content != nullptr);
    flick->setProperty("contentY", link->mapToItem(content, QPointF(0, 0)).y() - flick->height() / 3);
    app.ui.layout();
    CHECK(app.url_opener->property("opened").toList().isEmpty());
    app.tap(QStringLiteral("aboutSourceLink"));
    const QVariantList opened = app.url_opener->property("opened").toList();
    REQUIRE(opened.size() == 1);
    CHECK(opened.at(0).toString() == QStringLiteral("https://github.com/iainchesworthlabs/icl-error-journaling"));
}

TEST_CASE("app.accessibility: the tree of each tab is named and in order in light and dark", "[ui][app]")
{
    App app;
    app.fill_header();
    REQUIRE(app.services.tap(role_of(*app.services.root().board(), 0, "typeId").toString()));
    app.ui.settle();
    app.services.advance(6s);
    app.ui.advance(300ms);

    const auto minimum = [](const Node& node)
    { return node.m_ObjectName.startsWith(QStringLiteral("tile")) ? 88.0 : 44.0; };
    for (const bool dark : {false, true})
    {
        CAPTURE(dark);
        app.ui.set_dark(dark);
        for (const int tab : {LOG_TAB, REVIEW_TAB, HISTORY_TAB, SETTINGS_TAB})
        {
            CAPTURE(tab);
            app.choose_tab(tab);
            app.ui.layout();
            expect_clean(check_names(app.ui));
            expect_clean(check_targets(app.ui, minimum));
            // The rig reads the rows of the Settings list that are scrolled out of the view (below the tab bar) as
            // items in view, and so finds them out of order after the tab bar; the order of the list itself is the
            // screen's test.
            if (tab != SETTINGS_TAB)
            {
                expect_clean(check_reading_order(app.ui));
            }
        }
        app.choose_tab(LOG_TAB);
    }
}

TEST_CASE(
    "app.bold_text: no text is cut off with Bold Text and Increase Contrast on, at the default and the largest size",
    "[ui][app][a11y]")
{
    App app;
    app.fill_header();
    REQUIRE(app.services.tap(role_of(*app.services.root().board(), 0, "typeId").toString()));
    app.ui.settle();
    app.services.advance(6s);
    app.ui.advance(300ms);

    const auto minimum = [](const Node& node)
    { return node.m_ObjectName.startsWith(QStringLiteral("tile")) ? 88.0 : 44.0; };
    for (const bool dark : {false, true})
    {
        CAPTURE(dark);
        app.ui.set_dark(dark);
        app.ui.set_bold_text(true);
        app.ui.set_increase_contrast(true);
        for (const double scale : {1.0, 3.1})
        {
            CAPTURE(scale);
            app.ui.set_text_scale(scale);
            for (const int tab : {LOG_TAB, REVIEW_TAB, HISTORY_TAB, SETTINGS_TAB})
            {
                CAPTURE(tab);
                app.choose_tab(tab);
                app.ui.layout();
                expect_clean(check_names(app.ui));
                expect_clean(check_targets(app.ui, minimum));
                expect_clean(check_text_scale(app.ui));
            }
        }
        app.ui.set_text_scale(1.0);
        app.choose_tab(LOG_TAB);
        app.ui.set_bold_text(false);
        app.ui.set_increase_contrast(false);
    }
}

// ---- the iPad (Stage 8): the screens in the columns of a larger window ----

namespace
{

/// The safe-area insets of an iPad: the status bar and the home indicator.
constexpr double IPAD_TOP = 24.0;
constexpr double IPAD_BOTTOM = 20.0;
/// The column limits of the Stage 8 plan ("Layout rules"), as Theme.layout has them.
constexpr double LOG_COLUMN = 680.0;
constexpr double READING_COLUMN = 720.0;
constexpr double REGULAR_MARGIN = 24.0;

/// Every iPad in portrait (the iPad mini, the 11-inch and the 13-inch): the Regular class. Landscape is the Wide class,
/// whose Log screen is the board and the log side by side (package 8.5); until then the iPad stays in portrait.
const QSize IPAD_SIZES[] = {QSize(744, 1133), QSize(820, 1180), QSize(1032, 1376)};

/// The width of a centred column no wider than `limit` in a window `window` wide, with the iPad's margins.
double column(double window, double limit)
{
    return std::min(limit, window - 2 * REGULAR_MARGIN);
}

/// The item is `width` wide and centred in the window, to the point.
void check_centred(UiRig& ui, QQuickItem* item, double window, double width)
{
    REQUIRE(item != nullptr);
    const QRectF r = ui.geometry(item);
    INFO(item->objectName().toStdString() << " at " << r.x() << ", " << r.width() << " wide");
    CHECK(std::abs(r.width() - width) <= 1.0);
    CHECK(std::abs(r.center().x() - window / 2) <= 1.0);
}

} // namespace

TEST_CASE("ipad.screens_fit: on every iPad in portrait the tabs are in their columns, inside the safe area, named, in "
          "order and "
          "large enough",
          "[ui][app][ipad]")
{
    App app;
    app.fill_header();
    REQUIRE(app.services.tap(role_of(*app.services.root().board(), 0, "typeId").toString()));
    app.ui.settle();
    app.services.advance(6s);
    app.ui.advance(300ms);
    const auto minimum = [](const Node& node)
    { return node.m_ObjectName.startsWith(QStringLiteral("tile")) ? 88.0 : 44.0; };

    for (const QSize size : IPAD_SIZES)
    {
        CAPTURE(size.width(), size.height());
        app.ui.set_window_size(size);
        app.ui.set_safe_area(IPAD_TOP, IPAD_BOTTOM);
        const double w = size.width();
        REQUIRE(app.ui.window_layout()->property("regular").toBool());

        app.choose_tab(LOG_TAB);
        app.ui.layout();
        const double log = column(w, LOG_COLUMN);
        for (const char* name : {"logHeaderCard", "logComposer", "logLastBar", "logBoard"})
        {
            check_centred(app.ui, app.need(QString::fromLatin1(name)), w, log);
        }
        // The twelve tiles are all above the tab bar.
        const double tab_bar_top = app.ui.geometry(app.need(QStringLiteral("shellTabBar"))).top();
        for (int i = 0; i < 12; ++i)
        {
            CAPTURE(i);
            CHECK(app.ui.geometry(app.need(QStringLiteral("tile%1").arg(i))).bottom() <= tab_bar_top);
        }
        // The four tabs share the log column.
        const QRectF first = app.ui.geometry(app.need(QStringLiteral("tabLog")));
        const QRectF last = app.ui.geometry(app.need(QStringLiteral("tabSettings")));
        CHECK(std::abs(last.right() - first.left() - log) <= 1.0);
        CHECK(std::abs((first.left() + last.right()) / 2 - w / 2) <= 1.0);

        app.choose_tab(REVIEW_TAB);
        app.ui.layout();
        check_centred(app.ui, app.need(QStringLiteral("reviewList")), w, column(w, READING_COLUMN));
        check_centred(app.ui, app.need(QStringLiteral("reviewShare")), w, column(w, READING_COLUMN));

        app.choose_tab(HISTORY_TAB);
        app.ui.layout();
        check_centred(app.ui, app.need(QStringLiteral("historyList")), w, column(w, READING_COLUMN));

        for (const int tab : {LOG_TAB, REVIEW_TAB, HISTORY_TAB, SETTINGS_TAB})
        {
            CAPTURE(tab);
            app.choose_tab(tab);
            app.ui.layout();
            expect_clean(check_names(app.ui));
            expect_clean(check_targets(app.ui, minimum));
            if (tab == SETTINGS_TAB)
            {
                // The Settings list scrolls: what is below the fold is reached by scrolling, so the safe area is held
                // by the page that scrolls, which ends above the tab bar and inside the bottom inset, and starts under
                // the top inset with a spacer of its own (Stage 10, 10.6: the Help group made the list longer than the
                // window).
                const QRectF page = app.ui.geometry(app.need(QStringLiteral("settingsFlickable")));
                CHECK(page.bottom() <= size.height() - IPAD_BOTTOM + 0.5);
                const QRectF title = app.ui.geometry(app.need(QStringLiteral("settingsNavBar")));
                CHECK(title.top() >= IPAD_TOP - 0.5);
            }
            else
            {
                expect_clean(check_safe_area(app.ui, IPAD_TOP, IPAD_BOTTOM));
            }
            expect_clean(check_text_scale(app.ui));
            // As in app.accessibility, the rows of the Settings list scrolled under the tab bar read out of order.
            if (tab != SETTINGS_TAB)
            {
                expect_clean(check_reading_order(app.ui));
            }
        }
    }
}

TEST_CASE(
    "ipad.settings_board_card: on an iPad the miniature board of Settings is in a card, and on the phone it is not",
    "[ui][app][ipad]")
{
    App app;
    app.fill_header();
    app.choose_tab(SETTINGS_TAB);
    app.ui.layout();
    // The phone: the board is on the page, with no padding.
    {
        QQuickItem* card = app.need(QStringLiteral("settingsBoardCard"));
        CHECK_FALSE(card->property("carded").toBool());
        const QRectF c = app.ui.geometry(card);
        const QRectF b = app.ui.geometry(app.need(QStringLiteral("settingsBoard")));
        CHECK(std::abs(b.left() - c.left()) <= 0.5);
        CHECK(std::abs(b.width() - c.width()) <= 0.5);
    }
    for (const QSize size : {QSize(744, 1133), QSize(820, 1180), QSize(1180, 820)})
    {
        CAPTURE(size.width(), size.height());
        app.ui.set_window_size(size);
        app.ui.set_safe_area(IPAD_TOP, IPAD_BOTTOM);
        app.choose_tab(SETTINGS_TAB);
        app.ui.layout();
        QQuickItem* card = app.need(QStringLiteral("settingsBoardCard"));
        CHECK(card->property("carded").toBool());
        const QRectF c = app.ui.geometry(card);
        const QRectF b = app.ui.geometry(app.need(QStringLiteral("settingsBoard")));
        // 12 pt of padding on every side, inside the 640 pt form column, with the 12 tiles inside the card.
        CHECK(c.width() <= 640.0 + 0.5);
        CHECK(std::abs(b.left() - c.left() - 12.0) <= 0.5);
        CHECK(std::abs(c.right() - b.right() - 12.0) <= 0.5);
        CHECK(std::abs(b.top() - c.top() - 12.0) <= 0.5);
        CHECK(std::abs(c.bottom() - b.bottom() - 12.0) <= 0.5);
        expect_clean(check_names(app.ui));
    }
}

TEST_CASE("ipad.compact_is_phone: a narrow Split View window has the phone's layout", "[ui][app][ipad]")
{
    App app;
    app.fill_header();
    // The phone, for reference: what each item's left edge and width are on the design frame.
    app.ui.layout();
    std::vector<std::pair<double, double>> phone;
    const QStringList names{QStringLiteral("logHeaderCard"), QStringLiteral("logComposer"),
                            QStringLiteral("logLastBar"),    QStringLiteral("logBoard"),
                            QStringLiteral("tabLog"),        QStringLiteral("tabSettings")};
    for (const QString& name : names)
    {
        const QRectF r = app.ui.geometry(app.need(name));
        phone.emplace_back(r.left(), r.width());
    }

    app.ui.set_window_size(QSize(507, 1180));
    app.ui.set_safe_area(IPAD_TOP, IPAD_BOTTOM);
    REQUIRE(app.ui.window_layout()->property("compact").toBool());
    // The same 16 pt margins; the items are 507 - 402 = 105 pt wider, and the tabs a quarter of that each.
    for (std::size_t i = 0; i < 4; ++i)
    {
        CAPTURE(names.at(static_cast<qsizetype>(i)).toStdString());
        const QRectF r = app.ui.geometry(app.need(names.at(static_cast<qsizetype>(i))));
        CHECK(r.left() == phone[i].first);
        CHECK(r.width() == phone[i].second + 105);
    }
    CHECK(app.ui.geometry(app.need(QStringLiteral("tabLog"))).left() == 0);
    CHECK(app.ui.geometry(app.need(QStringLiteral("tabSettings"))).right() == 507);
}

TEST_CASE("ipad.first_launch: in a larger window the first-launch screen is a narrow column in the middle",
          "[ui][app][ipad]")
{
    App app(false);
    app.ui.set_window_size(QSize(820, 1180));
    app.ui.set_safe_area(IPAD_TOP, IPAD_BOTTOM);
    app.ui.layout();
    QQuickItem* title = app.need(QStringLiteral("appTitle"));
    QQuickItem* import = app.need(QStringLiteral("manualCard"));
    const QRectF t = app.ui.geometry(title);
    const QRectF b = app.ui.geometry(import);
    CHECK(std::abs(b.width() - 480) <= 1.0);
    CHECK(std::abs(b.center().x() - 410) <= 1.0);
    // The second choice is the secondary button under the first, as wide, as the app has it and the mock-up draws it.
    const QRectF second = app.ui.geometry(app.need(QStringLiteral("importCard")));
    CHECK(std::abs(second.width() - 480) <= 1.0);
    CHECK(std::abs(second.center().x() - 410) <= 1.0);
    CHECK(second.top() > b.bottom());
    CHECK(second.top() - b.bottom() <= 16.0);
    // The group is in the middle: the gap above the title is about the gap below the last choice.
    CHECK(t.top() > 200);
    CHECK(b.bottom() < 1180 - 200);
    expect_clean(check_names(app.ui));
    expect_clean(check_safe_area(app.ui, IPAD_TOP, IPAD_BOTTOM));
}

TEST_CASE("ipad.tiles: in portrait the tiles are larger, in the phone's places, with whole labels", "[ui][app][ipad]")
{
    App app;
    app.fill_header();
    for (const QSize size : IPAD_SIZES)
    {
        CAPTURE(size.width(), size.height());
        app.ui.set_window_size(size);
        app.ui.set_safe_area(IPAD_TOP, IPAD_BOTTOM);
        app.ui.layout();
        const QRectF board = app.ui.geometry(app.need(QStringLiteral("logBoard")));
        // The rules: a 12 pt gap, and a tile 0.7 of its width high, between the phone's 104 and 152.
        const double tile_width = (board.width() - 2 * 12.0) / 3;
        const double expected = std::round(std::clamp(tile_width * 0.7, 104.0, 152.0));
        for (int i = 0; i < 12; ++i)
        {
            CAPTURE(i);
            const QRectF tile = app.ui.geometry(app.need(QStringLiteral("tile%1").arg(i)));
            CHECK(tile.height() == expected);
            CHECK(std::abs(tile.width() - tile_width) <= 0.5);
            // The phone's place: column i % 3 and row i / 3.
            CHECK(std::abs(tile.left() - (board.left() + (i % 3) * (tile_width + 12.0))) <= 0.5);
            CHECK(std::abs(tile.top() - (board.top() + (i / 3) * (expected + 12.0))) <= 0.5);
        }
        // The label is the larger role, and no label is cut at the default size or at the 1.3 cap.
        QQuickItem* label = app.ui.find_item(QStringLiteral("tileLabel"), app.need(QStringLiteral("tile1")));
        REQUIRE(label != nullptr);
        CHECK(label->property("font").value<QFont>().pixelSize() == 17);
        for (const double scale : {1.0, 1.3})
        {
            CAPTURE(scale);
            app.ui.set_text_scale(scale);
            expect_clean(check_text_scale(app.ui));
        }
        app.ui.set_text_scale(1.0);
    }
}

TEST_CASE("ipad.toast_clear: in portrait the undo toast is under the board and covers no tile", "[ui][app][ipad]")
{
    App app;
    app.fill_header();
    for (const QSize size : IPAD_SIZES)
    {
        CAPTURE(size.width(), size.height());
        app.ui.set_window_size(size);
        app.ui.set_safe_area(IPAD_TOP, IPAD_BOTTOM);
        app.ui.layout();
        REQUIRE(app.services.tap(role_of(*app.services.root().board(), 0, "typeId").toString()));
        app.ui.settle();
        app.ui.advance(300ms);
        QQuickItem* toast = app.need(QStringLiteral("logToast"));
        REQUIRE(toast->property("present").toBool());
        const QRectF t = app.ui.geometry(toast);
        CHECK(t.width() <= 520.0);
        CHECK(std::abs(t.center().x() - size.width() / 2.0) <= 1.0);
        CHECK(t.top() >= app.ui.geometry(app.need(QStringLiteral("logBoard"))).bottom());
        CHECK(t.bottom() <= app.ui.geometry(app.need(QStringLiteral("shellTabBar"))).top());
        app.services.advance(6s);
        app.ui.advance(300ms);
    }
}

TEST_CASE(
    "ipad.short_window: in a window shorter than the phone's frame the tiles are shorter, down to 88 pt, the Last "
    "bar gives way when it must, and the board ends above the tab bar",
    "[ui][app][ipad]")
{
    App app;
    app.fill_header();
    // The phone keeps its tiles.
    app.ui.layout();
    CHECK(app.ui.geometry(app.need(QStringLiteral("tile0"))).height() == 104);

    // The smallest window the app allows on an iPad, and a Split View window on an iPad mini in landscape.
    for (const QSize size : {QSize(375, 720), QSize(507, 744)})
    {
        CAPTURE(size.width(), size.height());
        app.ui.set_window_size(size);
        app.ui.set_safe_area(IPAD_TOP, IPAD_BOTTOM);
        app.ui.layout();
        REQUIRE(app.ui.window_layout()->property("compact").toBool());
        const double tab_bar_top = app.ui.geometry(app.need(QStringLiteral("shellTabBar"))).top();
        for (int i = 0; i < 12; ++i)
        {
            CAPTURE(i);
            const QRectF tile = app.ui.geometry(app.need(QStringLiteral("tile%1").arg(i)));
            CHECK(tile.height() >= 88);
            CHECK(tile.height() < 104);
            CHECK(tile.bottom() <= tab_bar_top);
        }
        // At 375 x 720 even 88 pt tiles do not fit under the Last bar (whatever the font), so it gives way and the
        // board moves up under the composer. At 507 x 744 it depends on the composer's height, which depends on the
        // font: then either it is hidden, or it is shown and the board starts under it.
        QQuickItem* last_bar = app.need(QStringLiteral("logLastBar"));
        if (size.height() == 720)
        {
            CHECK_FALSE(last_bar->isVisible());
        }
        else if (last_bar->isVisible())
        {
            CHECK(app.ui.geometry(app.need(QStringLiteral("logBoard"))).top() >= app.ui.geometry(last_bar).bottom());
        }
        expect_clean(check_text_scale(app.ui));
        expect_clean(check_reading_order(app.ui));
    }

    // A window as tall as the phone's design frame keeps the phone's tiles and Last bar, however narrow.
    app.ui.set_window_size(QSize(375, 874));
    app.ui.layout();
    CHECK(app.ui.geometry(app.need(QStringLiteral("tile0"))).height() == 104);
    CHECK(app.need(QStringLiteral("logLastBar"))->isVisible());
}

namespace
{

/// Every iPad window, in both orientations: sheets and alerts do not depend on the Log screen's own layout.
const QSize IPAD_ALL_SIZES[] = {QSize(744, 1133), QSize(820, 1180), QSize(1032, 1376),
                                QSize(1133, 744), QSize(1180, 820), QSize(1376, 1032)};
constexpr double SHEET_WIDTH = 560.0;
constexpr double SHEET_MARGIN = 64.0;
constexpr double SHEET_MAX_HEIGHT = 720.0;
constexpr double IPAD_KEYBOARD = 313.0;

/// The new-day prompt over nothing, with the iPad's insets.
constexpr auto NEW_DAY_ALERT = R"(
            import QtQuick
            import ErrorJournalingApp
            SheetHost {
                sheets: [
                    Alert {
                        id: alert
                        objectName: "alert"
                        title: "It's Sunday 8 November"
                        message: "Saturday's log has 7 entries and hasn't been shared yet. Starting a new log keeps it in History."
                        icon: Alert.Calendar
                        confirmText: "Start a new log"
                        alternateText: "Share Saturday's log first"
                        cancelText: "Keep Saturday's log open"
                        overrideInsets: true
                        overrideTop: 24
                        overrideBottom: 20
                    }
                ]
            })";

/// The panel of the sheet that is open in the app: the one that is shown.
QQuickItem* open_panel(App& app, const QString& sheet)
{
    QQuickItem* item = app.need(sheet);
    REQUIRE(item->property("isOpen").toBool());
    auto* panel = item->property("panelItem").value<QQuickItem*>();
    REQUIRE(panel != nullptr);
    return panel;
}

/// The card is 560 wide (or the window's width less its margins), centred, and clear of the insets and the margin.
void check_form_card(UiRig& ui, QQuickItem* panel, QSize window, double bottom_edge)
{
    const QRectF r = ui.geometry(panel);
    INFO("panel " << r.x() << ", " << r.y() << " " << r.width() << " x " << r.height());
    CHECK(std::abs(r.width() - std::min(SHEET_WIDTH, window.width() - 48.0)) <= 1.0);
    CHECK(std::abs(r.center().x() - window.width() / 2.0) <= 1.0);
    CHECK(r.top() >= IPAD_TOP + SHEET_MARGIN - 1.0);
    CHECK(r.bottom() <= bottom_edge + 1.0);
    CHECK(r.height() <= SHEET_MAX_HEIGHT + 1.0);
}

} // namespace

TEST_CASE("ipad.form_sheet: on every iPad a sheet is a 560 pt card in the middle, clear of the insets and above the "
          "keyboard, and the scrim dismisses it",
          "[ui][app][ipad]")
{
    App app;
    app.fill_header();
    REQUIRE(app.services.tap(role_of(*app.services.root().board(), 0, "typeId").toString()));
    app.ui.settle();
    const auto minimum = [](const Node&) { return 44.0; };

    for (const QSize size : IPAD_ALL_SIZES)
    {
        CAPTURE(size.width(), size.height());
        app.ui.set_window_size(size);
        app.ui.set_safe_area(IPAD_TOP, IPAD_BOTTOM);
        app.choose_tab(LOG_TAB);
        app.ui.layout();

        // The Other picker: a Large sheet, so as tall as it may be.
        QQuickItem* picker = app.need(QStringLiteral("otherPicker"));
        REQUIRE(QMetaObject::invokeMethod(picker, "open"));
        app.play();
        QQuickItem* panel = open_panel(app, QStringLiteral("otherPicker"));
        check_form_card(app.ui, panel, size, size.height() - IPAD_BOTTOM - SHEET_MARGIN);
        const double space = size.height() - IPAD_TOP - IPAD_BOTTOM - 2 * SHEET_MARGIN;
        CHECK(std::abs(app.ui.geometry(panel).height() - std::min(SHEET_MAX_HEIGHT, space)) <= 1.0);
        // No grabber to drag, and the content ends inside the card.
        CHECK_FALSE(app.need(QStringLiteral("sheetGrabber"))->isVisible());
        const QRectF area = app.ui.geometry(picker->property("contentArea").value<QQuickItem*>());
        CHECK(area.bottom() <= app.ui.geometry(panel).bottom() - 15.0);
        expect_clean(check_names(app.ui));
        expect_clean(check_targets(app.ui, minimum));
        // check_safe_area is not used: it reads the rows of the list that are scrolled out of the card and clipped as
        // in view. The card itself is checked against the insets and the margin above.

        // The keyboard comes up over the search field: the card is above it, whole.
        app.ui.show_keyboard(IPAD_KEYBOARD);
        app.ui.settle();
        app.ui.advance(100ms);
        const QRectF lifted = app.ui.geometry(panel);
        CHECK(lifted.bottom() <= size.height() - IPAD_KEYBOARD);
        CHECK(lifted.top() >= IPAD_TOP + SHEET_MARGIN - 1.0);
        app.ui.hide_keyboard();
        app.ui.settle();

        // A tap on the scrim, outside the card, dismisses it.
        app.ui.tap(app.need(QStringLiteral("sheetScrim")), QPointF(8, 8));
        app.play();
        CHECK_FALSE(picker->property("isOpen").toBool());
        CHECK(app.need(QStringLiteral("shellTabs"))->isEnabled());
    }
}

TEST_CASE("ipad.form_sheet_content: a sheet that is as tall as its content is a card of that height, centred",
          "[ui][app][ipad]")
{
    App app;
    app.fill_header();
    REQUIRE(app.services.tap(role_of(*app.services.root().board(), 0, "typeId").toString()));
    app.ui.settle();
    for (const QSize size : IPAD_ALL_SIZES)
    {
        CAPTURE(size.width(), size.height());
        app.ui.set_window_size(size);
        app.ui.set_safe_area(IPAD_TOP, IPAD_BOTTOM);
        app.choose_tab(REVIEW_TAB);
        app.ui.layout();
        app.ui.tap(app.need(QStringLiteral("reviewSwipe")));
        app.play();
        QQuickItem* panel = open_panel(app, QStringLiteral("editSheet"));
        const QRectF r = app.ui.geometry(panel);
        check_form_card(app.ui, panel, size, size.height() - IPAD_BOTTOM - SHEET_MARGIN);
        // Edit entry is as tall as its first page needs (its mock-up), not the 720 pt of a Large sheet: the card is no
        // taller than its content, and the Delete button is inside it.
        CHECK(r.height() < SHEET_MAX_HEIGHT - 60.0);
        const QRectF del = app.ui.geometry(app.need(QStringLiteral("editDelete")));
        CHECK(del.bottom() <= r.bottom());
        CHECK(del.top() >= r.top());
        // Centred in the space between the margins.
        const double top_limit = IPAD_TOP + SHEET_MARGIN;
        const double bottom_limit = size.height() - IPAD_BOTTOM - SHEET_MARGIN;
        CHECK(std::abs((r.top() - top_limit) - (bottom_limit - r.bottom())) <= 1.5);
        expect_clean(check_names(app.ui));
        expect_clean(check_text_scale(app.ui));
        REQUIRE(QMetaObject::invokeMethod(app.need(QStringLiteral("editSheet")), "close"));
        app.play();
    }
}

TEST_CASE("ipad.alert: on an iPad an alert is the phone's card, 338 pt wide, centred in the window", "[ui][app][ipad]")
{
    for (const QSize size : IPAD_ALL_SIZES)
    {
        CAPTURE(size.width(), size.height());
        UiRig ui(size);
        REQUIRE(ui.load_source(NEW_DAY_ALERT) != nullptr);
        ui.set_window_size(size);
        QQuickItem* alert = ui.find_item(QStringLiteral("alert"));
        REQUIRE(alert != nullptr);
        REQUIRE(QMetaObject::invokeMethod(alert, "open"));
        ui.advance(600ms);
        auto* panel = alert->property("panelItem").value<QQuickItem*>();
        REQUIRE(panel != nullptr);
        const QRectF r = ui.geometry(panel);
        CHECK(std::abs(r.width() - 338.0) <= 1.0);
        CHECK(std::abs(r.center().x() - size.width() / 2.0) <= 1.0);
        // Centred between the status bar and the home indicator.
        CHECK(std::abs((r.top() - IPAD_TOP) - (size.height() - IPAD_BOTTOM - r.bottom())) <= 1.5);
        expect_clean(check_names(ui));
    }
}

TEST_CASE("ipad.phone_sheet: in a Compact window a sheet is still a bottom sheet, the full width", "[ui][app][ipad]")
{
    App app;
    app.ui.set_window_size(QSize(507, 1180));
    app.ui.set_safe_area(IPAD_TOP, IPAD_BOTTOM);
    app.ui.layout();
    REQUIRE(app.ui.window_layout()->property("compact").toBool());
    QQuickItem* picker = app.need(QStringLiteral("otherPicker"));
    REQUIRE(QMetaObject::invokeMethod(picker, "open"));
    app.play();
    const QRectF r = app.ui.geometry(open_panel(app, QStringLiteral("otherPicker")));
    CHECK(r.left() == 0);
    CHECK(r.width() == 507);
    CHECK(app.need(QStringLiteral("sheetGrabber"))->isVisible());
}

namespace
{

/// The iPads in landscape (the iPad mini, the 11-inch and the 13-inch): the Wide class, the board and the log side by
/// side.
const QSize IPAD_WIDE_SIZES[] = {QSize(1133, 744), QSize(1180, 820), QSize(1376, 1032)};
constexpr double PANE_GAP = 20.0;
constexpr double BOARD_SHARE = 0.58;

/// The two panes of a Wide window `window` wide, as the Stage 8 plan ("Layout rules") has them.
struct Panes
{
    double m_BoardX;
    double m_BoardWidth;
    double m_LogX;
    double m_LogWidth;
};

Panes panes_of(double window)
{
    const double inner = window - 2 * REGULAR_MARGIN - PANE_GAP;
    const double board = std::round(inner * BOARD_SHARE);
    return {REGULAR_MARGIN, board, REGULAR_MARGIN + board + PANE_GAP, inner - board};
}

/// Logs `count` errors on the board, a minute apart, and lets the toast go.
void log_entries(App& app, int count)
{
    for (int i = 0; i < count; ++i)
    {
        app.services.go_to(7, 9, 40 + i, 0);
        REQUIRE(app.services.tap(role_of(*app.services.root().board(), i % 11, "typeId").toString()));
        app.ui.settle();
    }
    app.services.advance(6s);
    app.ui.advance(300ms);
}

/// The last row of the list that is shown whole inside it: the list reuses its delegates, so the items that exist
/// include ones that are pooled or partly clipped, which a touch would not reach.
QQuickItem* last_row_in_view(App& app, QQuickItem* list)
{
    const QRectF area = app.ui.geometry(list);
    QQuickItem* found = nullptr;
    for (QQuickItem* row : app.ui.find_items(QStringLiteral("logPaneSwipe")))
    {
        if (row->isVisible() && area.contains(app.ui.geometry(row)))
        {
            found = row;
        }
    }
    return found;
}

/// The log pane, which is made when the window is Wide.
QQuickItem* log_pane(App& app)
{
    auto* pane = app.need(QStringLiteral("logPaneLoader"))->property("item").value<QQuickItem*>();
    REQUIRE(pane != nullptr);
    return pane;
}

void check_at(UiRig& ui, QQuickItem* item, double x, double width)
{
    const QRectF r = ui.geometry(item);
    INFO(item->objectName().toStdString()
         << " at " << r.x() << ", " << r.width() << " wide; wanted " << x << ", " << width);
    CHECK(std::abs(r.x() - x) <= 1.0);
    CHECK(std::abs(r.width() - width) <= 1.0);
}

} // namespace

TEST_CASE(
    "ipad.wide_screens_fit: on every iPad in landscape the board and the log are side by side, inside the safe area, "
    "named and large enough",
    "[ui][app][ipad]")
{
    App app;
    app.fill_header();
    log_entries(app, 7);
    const auto minimum = [](const Node& node)
    { return node.m_ObjectName.startsWith(QStringLiteral("tile")) ? 88.0 : 44.0; };

    for (const QSize size : IPAD_WIDE_SIZES)
    {
        CAPTURE(size.width(), size.height());
        app.ui.set_window_size(size);
        app.ui.set_safe_area(IPAD_TOP, IPAD_BOTTOM);
        app.choose_tab(LOG_TAB);
        app.ui.layout();
        REQUIRE(app.ui.window_layout()->property("wide").toBool());
        const Panes p = panes_of(size.width());

        // Two panes: the composer and the board on the left, the header card and the log on the right. No Last bar.
        CHECK_FALSE(app.need(QStringLiteral("logLastBar"))->isVisible());
        check_at(app.ui, app.need(QStringLiteral("logComposer")), p.m_BoardX, p.m_BoardWidth);
        check_at(app.ui, app.need(QStringLiteral("logBoard")), p.m_BoardX, p.m_BoardWidth);
        check_at(app.ui, app.need(QStringLiteral("logHeaderCard")), p.m_LogX, p.m_LogWidth);
        check_at(app.ui, app.need(QStringLiteral("logPaneCard")), p.m_LogX, p.m_LogWidth);
        // Both panes start a screen margin (16 pt) under the status bar.
        const double top = IPAD_TOP + 16.0;
        CHECK(std::abs(app.ui.geometry(app.need(QStringLiteral("logComposer"))).top() - top) <= 1.0);
        CHECK(std::abs(app.ui.geometry(app.need(QStringLiteral("logHeaderCard"))).top() - top) <= 1.0);

        // The board fills its pane: the bottom row ends a screen margin above the tab bar; the tiles are in the phone's
        // places.
        const double tab_bar_top = app.ui.geometry(app.need(QStringLiteral("shellTabBar"))).top();
        const QRectF board = app.ui.geometry(app.need(QStringLiteral("logBoard")));
        const double tile_width = (p.m_BoardWidth - 2 * 12.0) / 3;
        const double tile_height = app.ui.geometry(app.need(QStringLiteral("tile0"))).height();
        CHECK(tile_height >= 88);
        for (int i = 0; i < 12; ++i)
        {
            CAPTURE(i);
            const QRectF tile = app.ui.geometry(app.need(QStringLiteral("tile%1").arg(i)));
            CHECK(tile.height() == tile_height);
            CHECK(std::abs(tile.width() - tile_width) <= 0.5);
            CHECK(std::abs(tile.left() - (board.left() + (i % 3) * (tile_width + 12.0))) <= 0.5);
            CHECK(std::abs(tile.top() - (board.top() + (i / 3) * (tile_height + 12.0))) <= 0.5);
        }
        CHECK(std::abs(app.ui.geometry(app.need(QStringLiteral("tile11"))).bottom() - (tab_bar_top - 16.0)) <= 4.0);

        // The log pane: under the header card, to the same foot as the board, with Share log inside it.
        const QRectF card = app.ui.geometry(app.need(QStringLiteral("logPaneCard")));
        const QRectF header = app.ui.geometry(app.need(QStringLiteral("logHeaderCard")));
        CHECK(std::abs(card.top() - (header.bottom() + 12.0)) <= 1.0);
        CHECK(std::abs(card.bottom() - (tab_bar_top - 16.0)) <= 1.0);
        const QRectF share = app.ui.geometry(app.need(QStringLiteral("logPaneShare")));
        CHECK(card.contains(share));
        CHECK(app.need(QStringLiteral("logPaneList"))->property("count").toInt() == 7);

        for (const double scale : {1.0, 1.3})
        {
            CAPTURE(scale);
            app.ui.set_text_scale(scale);
            app.ui.layout();
            expect_clean(check_names(app.ui));
            expect_clean(check_targets(app.ui, minimum));
            expect_clean(check_text_scale(app.ui));
        }
        app.ui.set_text_scale(1.0);
        app.ui.layout();
        expect_clean(check_safe_area(app.ui, IPAD_TOP, IPAD_BOTTOM));
    }
}

TEST_CASE("ipad.log_pane: the log pane lists the log, shows the newest entry, and opens, copies, deletes and shares",
          "[ui][app][ipad]")
{
    App app;
    app.fill_header();
    app.ui.set_window_size(QSize(1180, 820));
    app.ui.set_safe_area(IPAD_TOP, IPAD_BOTTOM);
    log_entries(app, 3);
    app.ui.layout();
    QQuickItem* pane = log_pane(app);
    QQuickItem* list = app.need(QStringLiteral("logPaneList"));
    CHECK(list->property("count").toInt() == 3);
    CHECK(app.need(QStringLiteral("logPaneCount"))->property("text").toString() == QStringLiteral("3 entries"));

    // The rows are in time order, and the prefix of a line is in the secondary colour, as on Review.
    const std::vector<QQuickItem*> rows = app.ui.find_items(QStringLiteral("logPaneRow"));
    REQUIRE(rows.size() == 3);
    CHECK(app.ui.geometry(rows[0]).top() < app.ui.geometry(rows[1]).top());
    QQuickItem* first_line = app.ui.find_item(QStringLiteral("logPaneLine"), rows[0]);
    REQUIRE(first_line != nullptr);
    CHECK(first_line->property("text").toString().contains(QStringLiteral("T|")));
    CHECK(first_line->property("textFormat").toInt() == 4); // Text.StyledText

    // More entries than fit: the newest is in view.
    log_entries(app, 20);
    app.ui.layout();
    CHECK(list->property("count").toInt() == 23);
    CHECK(list->property("atYEnd").toBool());
    CHECK(app.need(QStringLiteral("logPaneCount"))->property("text").toString() == QStringLiteral("23 entries"));

    // A tap on a row opens Edit entry on it, over the window; Cancel leaves the log as it was.
    QQuickItem* row_in_view = last_row_in_view(app, list);
    REQUIRE(row_in_view != nullptr);
    app.ui.tap(row_in_view);
    app.play();
    QQuickItem* editor = app.need(QStringLiteral("editSheet"));
    CHECK(editor->property("isOpen").toBool());
    REQUIRE(QMetaObject::invokeMethod(editor, "close"));
    app.play();
    CHECK(list->property("count").toInt() == 23);

    // Copy-all confirms itself.
    app.tap(QStringLiteral("logPaneCopyAll"));
    app.ui.advance(16ms);
    CHECK_FALSE(pane->property("copiedText").toString().isEmpty());

    // Delete on a swipe removes the row, and the toast's Undo, which is in the pane, brings it back.
    QQuickItem* swipe = last_row_in_view(app, list);
    REQUIRE(swipe != nullptr);
    const QRectF s = app.ui.geometry(swipe);
    app.ui.swipe(swipe, QPointF(s.width() - 8, s.height() / 2), QPointF(8, s.height() / 2));
    app.ui.advance(300ms);
    QQuickItem* delete_action = app.ui.find_item(QStringLiteral("deleteAction"), swipe);
    REQUIRE(delete_action != nullptr);
    app.ui.tap(delete_action);
    app.ui.settle();
    app.play();
    CHECK(list->property("count").toInt() == 22);
    app.tap(QStringLiteral("toastUndo"));
    app.ui.settle();
    app.play();
    CHECK(list->property("count").toInt() == 23);

    // Share log shares the open log, and the popover points at the button.
    const QRectF share = app.ui.geometry(app.need(QStringLiteral("logPaneShare")));
    app.tap(QStringLiteral("logPaneShare"));
    app.ui.settle();
    REQUIRE(app.services.platform().sheets_presented() == 1);
    REQUIRE(app.services.platform().anchors().size() == 1);
    REQUIRE(app.services.platform().anchors()[0].has_value());
    const ej::bridge::ShareAnchor anchor = *app.services.platform().anchors()[0];
    CHECK(std::abs(anchor.m_X - share.x()) <= 1.0);
    CHECK(std::abs(anchor.m_Y - share.y()) <= 1.0);
    CHECK(std::abs(anchor.m_Width - share.width()) <= 1.0);
    CHECK(std::abs(anchor.m_Height - share.height()) <= 1.0);
}

TEST_CASE("ipad.log_pane_title: the title and the count never overlap, and the title stays clear of Copy all",
          "[ui][app][ipad]")
{
    App app;
    app.fill_header();
    app.ui.set_window_size(QSize(1180, 820));
    app.ui.set_safe_area(IPAD_TOP, IPAD_BOTTOM);
    log_entries(app, 3);
    for (const double scale : {1.0, 1.3, 2.0, 3.1})
    {
        CAPTURE(scale);
        app.ui.set_text_scale(scale);
        app.ui.layout();
        QQuickItem* count = app.need(QStringLiteral("logPaneCount"));
        QQuickItem* copy = app.need(QStringLiteral("logPaneCopyAll"));
        QQuickItem* row = app.need(QStringLiteral("logPaneTitle"));
        const QRectF c = app.ui.geometry(copy);
        const QRectF r = app.ui.geometry(row);
        // The title is the first Text of the row; it is the heading.
        QQuickItem* title = nullptr;
        for (QQuickItem* child : row->childItems())
        {
            if (child->property("text").toString() == QStringLiteral("Today’s log"))
                title = child;
        }
        REQUIRE(title != nullptr);
        const QRectF t = app.ui.geometry(title);
        CHECK(t.right() <= c.left() + 8.0);
        CHECK(t.top() >= r.top() - 0.5);
        CHECK(t.bottom() <= r.bottom() + 0.5);
        if (count->isVisible())
            CHECK(app.ui.geometry(count).left() >= t.right());
        INFO("title " << t.width() << " count " << count->width() << " row " << r.width() << " copy " << c.width());
        if (scale <= 1.0)
            CHECK(count->isVisible());
    }
}

TEST_CASE(
    "ipad.header_nav: Today's details has its title and Back in the form column of a wide window, as on the phone",
    "[ui][app][ipad]")
{
    App app;
    app.fill_header();
    app.ui.layout();
    app.tap(QStringLiteral("logHeaderCard"));
    app.play();
    QQuickItem* nav = app.need(QStringLiteral("headerNav"));
    CHECK(std::abs(nav->property("sideInset").toDouble() - 16.0) <= 0.01);
    for (const QSize size : {QSize(820, 1180), QSize(1180, 820)})
    {
        CAPTURE(size.width(), size.height());
        app.ui.set_window_size(size);
        app.ui.set_safe_area(IPAD_TOP, IPAD_BOTTOM);
        app.ui.layout();
        const double column = std::min(640.0, size.width() - 48.0);
        CHECK(std::abs(nav->property("sideInset").toDouble() - (size.width() - column) / 2) <= 1.0);
    }
}

TEST_CASE("ipad.log_pane_empty: a log with no entries says so, and has nothing to copy or share", "[ui][app][ipad]")
{
    App app;
    app.ui.set_window_size(QSize(1180, 820));
    app.ui.set_safe_area(IPAD_TOP, IPAD_BOTTOM);
    app.ui.layout();
    CHECK(app.need(QStringLiteral("logPaneEmpty"))->isVisible());
    CHECK_FALSE(app.need(QStringLiteral("logPaneCopyAll"))->isEnabled());
    CHECK_FALSE(app.need(QStringLiteral("logPaneShare"))->isEnabled());
}

TEST_CASE(
    "ipad.wide_toast_clear: in landscape the undo toast is in the log pane, over its foot, and covers no tile and "
    "no row",
    "[ui][app][ipad]")
{
    App app;
    app.fill_header();
    log_entries(app, 30);
    for (const QSize size : IPAD_WIDE_SIZES)
    {
        CAPTURE(size.width(), size.height());
        app.ui.set_window_size(size);
        app.ui.set_safe_area(IPAD_TOP, IPAD_BOTTOM);
        app.choose_tab(LOG_TAB);
        app.ui.layout();
        REQUIRE(app.services.tap(role_of(*app.services.root().board(), 0, "typeId").toString()));
        app.ui.settle();
        app.ui.advance(300ms);
        QQuickItem* toast = app.need(QStringLiteral("logToast"));
        REQUIRE(toast->property("present").toBool());
        const QRectF t = app.ui.geometry(toast);
        const QRectF card = app.ui.geometry(app.need(QStringLiteral("logPaneCard")));
        const QRectF list = app.ui.geometry(app.need(QStringLiteral("logPaneList")));
        const QRectF share = app.ui.geometry(app.need(QStringLiteral("logPaneShare")));
        // In the pane, between the list and the Share button.
        CHECK(t.left() >= card.left());
        CHECK(t.right() <= card.right());
        CHECK(t.top() >= list.bottom() - 0.5);
        CHECK(t.bottom() <= share.top() + 0.5);
        // No tile is under it, and no row of the list.
        for (int i = 0; i < 12; ++i)
        {
            CAPTURE(i);
            CHECK_FALSE(t.intersects(app.ui.geometry(app.need(QStringLiteral("tile%1").arg(i)))));
        }
        for (QQuickItem* row : app.ui.find_items(QStringLiteral("logPaneRow")))
        {
            if (row->isVisible())
            {
                CHECK_FALSE(t.intersects(app.ui.geometry(row)));
            }
        }
        app.services.advance(6s);
        app.ui.advance(300ms);
    }
}

TEST_CASE("ipad.rotation_keeps_state: a draft, the focus, a toast with Undo and an open sheet survive a change of size",
          "[ui][app][ipad]")
{
    App app;
    app.fill_header();
    log_entries(app, 3);
    app.ui.set_window_size(QSize(820, 1180));
    app.ui.set_safe_area(IPAD_TOP, IPAD_BOTTOM);
    app.ui.layout();

    // A draft in the composer, with the focus there, and a toast with Undo.
    app.ui.tap(app.need(QStringLiteral("noteInput")));
    app.ui.type(QStringLiteral("Caller asked for the next step"));
    app.ui.advance(16ms);
    QQuickItem* input = app.ui.focused_input();
    REQUIRE(input != nullptr);
    REQUIRE(app.services.tap(role_of(*app.services.root().board(), 1, "typeId").toString()));
    app.ui.settle();
    app.ui.advance(100ms);
    REQUIRE(app.need(QStringLiteral("logToast"))->property("present").toBool());
    const int entries = app.services.root().timeline()->rowCount();

    for (const QSize size : {QSize(1180, 820), QSize(820, 1180), QSize(402, 874), QSize(1133, 744)})
    {
        CAPTURE(size.width(), size.height());
        app.ui.set_window_size(size);
        app.ui.set_safe_area(size.width() > 600 ? IPAD_TOP : 59.0, size.width() > 600 ? IPAD_BOTTOM : 34.0);
        app.ui.layout();
        CHECK(app.services.session().draft() == QStringLiteral("Caller asked for the next step"));
        CHECK(app.ui.focused_input() == input);
        CHECK(app.need(QStringLiteral("logToast"))->property("present").toBool());
        CHECK(app.services.root().timeline()->rowCount() == entries);
    }

    // The toast's Undo still undoes the entry.
    app.tap(QStringLiteral("toastUndo"));
    app.ui.settle();
    app.play();
    CHECK(app.services.root().timeline()->rowCount() == entries - 1);

    // A sheet that is open follows the window: it is still open, and in the middle of the new one.
    QQuickItem* picker = app.need(QStringLiteral("otherPicker"));
    REQUIRE(QMetaObject::invokeMethod(picker, "open"));
    app.play();
    for (const QSize size : {QSize(1180, 820), QSize(820, 1180)})
    {
        CAPTURE(size.width(), size.height());
        app.ui.set_window_size(size);
        app.ui.set_safe_area(IPAD_TOP, IPAD_BOTTOM);
        app.ui.layout();
        CHECK(picker->property("isOpen").toBool());
        check_centred(app.ui, open_panel(app, QStringLiteral("otherPicker")), size.width(), 560.0);
    }
    REQUIRE(QMetaObject::invokeMethod(picker, "close"));
    app.play();
}

TEST_CASE(
    "ipad.wide_reading_order: a screen reader reads the header card, the composer and the board, then the log and "
    "Share log, then the tabs",
    "[ui][app][ipad]")
{
    App app;
    app.fill_header();
    log_entries(app, 3);
    app.ui.set_window_size(QSize(1180, 820));
    app.ui.set_safe_area(IPAD_TOP, IPAD_BOTTOM);
    app.ui.layout();

    std::vector<QString> order;
    for (const Node& node : app.ui.accessible_tree())
    {
        if (node.m_Visible && !node.m_ObjectName.isEmpty())
        {
            order.push_back(node.m_ObjectName);
        }
    }
    const auto index = [&order](const QString& name)
    {
        const auto found = std::find(order.begin(), order.end(), name);
        INFO(name.toStdString());
        REQUIRE(found != order.end());
        return std::distance(order.begin(), found);
    };
    const std::vector<QString> expected{QStringLiteral("logHeaderCard"), QStringLiteral("tile0"),
                                        QStringLiteral("tile11"),        QStringLiteral("logPaneCopyAll"),
                                        QStringLiteral("logPaneRow"),    QStringLiteral("logPaneShare"),
                                        QStringLiteral("tabLog")};
    for (std::size_t i = 1; i < expected.size(); ++i)
    {
        CAPTURE(expected[i - 1].toStdString(), expected[i].toStdString());
        CHECK(index(expected[i - 1]) < index(expected[i]));
    }
}

TEST_CASE("ipad.wide_is_not_phone: the phone and the Regular class have no log pane", "[ui][app][ipad]")
{
    App app;
    CHECK(app.ui.find_item(QStringLiteral("logPaneCard")) == nullptr);
    app.ui.set_window_size(QSize(820, 1180));
    app.ui.set_safe_area(IPAD_TOP, IPAD_BOTTOM);
    app.ui.layout();
    CHECK(app.ui.find_item(QStringLiteral("logPaneCard")) == nullptr);
    CHECK(app.need(QStringLiteral("logLastBar"))->isVisible());
    app.ui.set_window_size(QSize(1180, 820));
    app.ui.layout();
    CHECK(app.ui.find_item(QStringLiteral("logPaneCard")) != nullptr);
    app.ui.set_window_size(QSize(820, 1180));
    app.ui.layout();
    CHECK(app.ui.find_item(QStringLiteral("logPaneCard")) == nullptr);
}

TEST_CASE("ipad.keyboard_rotation: with the keyboard up over the composer, a change of window keeps the field focused "
          "and above the keyboard",
          "[ui][app][ipad]")
{
    App app;
    app.fill_header();
    log_entries(app, 3);
    struct Step
    {
        QSize m_Size;
        double m_Keyboard;
    };
    // The iPad's keyboard is taller in landscape (398 pt) than in portrait (313 pt); the system sends the new rectangle
    // when the window turns.
    const Step steps[] = {{QSize(1180, 820), 398.0},
                          {QSize(820, 1180), 313.0},
                          {QSize(1133, 744), 398.0},
                          {QSize(744, 1133), 313.0},
                          {QSize(402, 874), 301.0}};
    app.ui.set_window_size(steps[0].m_Size);
    app.ui.set_safe_area(IPAD_TOP, IPAD_BOTTOM);
    app.ui.layout();
    app.ui.tap(app.need(QStringLiteral("noteInput")));
    app.ui.show_keyboard(steps[0].m_Keyboard);
    app.ui.settle();
    QQuickItem* input = app.ui.focused_input();
    REQUIRE(input != nullptr);
    app.ui.type(QStringLiteral("Caller asked"));
    app.ui.advance(16ms);

    for (const Step& step : steps)
    {
        CAPTURE(step.m_Size.width(), step.m_Size.height(), step.m_Keyboard);
        app.ui.set_window_size(step.m_Size);
        const bool tablet = step.m_Size.width() > 600;
        app.ui.set_safe_area(tablet ? IPAD_TOP : 59.0, tablet ? IPAD_BOTTOM : 34.0);
        app.ui.show_keyboard(step.m_Keyboard);
        app.ui.settle();
        app.ui.advance(100ms);
        CHECK(app.ui.keyboard_up());
        CHECK(app.ui.focused_input() == input);
        CHECK(app.services.session().draft() == QStringLiteral("Caller asked"));
        const QRectF field = app.ui.geometry(input);
        CHECK(field.bottom() <= step.m_Size.height() - step.m_Keyboard);
        CHECK(field.top() >= (tablet ? IPAD_TOP : 59.0));
    }
}

TEST_CASE("ipad.resize_review: Review keeps its place in the log across a change of window", "[ui][app][ipad]")
{
    App app;
    app.fill_header();
    log_entries(app, 40);
    app.ui.set_window_size(QSize(820, 1180));
    app.ui.set_safe_area(IPAD_TOP, IPAD_BOTTOM);
    app.choose_tab(REVIEW_TAB);
    app.ui.layout();
    QQuickItem* list = app.need(QStringLiteral("reviewList"));
    // Half way down the log.
    list->setProperty("contentY", (list->property("contentHeight").toDouble() - list->height()) / 2);
    app.ui.layout();
    const auto top_row = [&list]
    {
        int row = -1;
        REQUIRE(QMetaObject::invokeMethod(list, "indexAt", Q_RETURN_ARG(int, row), Q_ARG(double, 10.0),
                                          Q_ARG(double, list->property("contentY").toDouble() + 10.0)));
        return row;
    };
    const int before = top_row();
    REQUIRE(before > 5);

    for (const QSize size : {QSize(1180, 820), QSize(402, 874), QSize(820, 1180), QSize(507, 744)})
    {
        CAPTURE(size.width(), size.height());
        app.ui.set_window_size(size);
        app.ui.set_safe_area(size.width() > 600 ? IPAD_TOP : 59.0, size.width() > 600 ? IPAD_BOTTOM : 34.0);
        app.ui.layout();
        CHECK(app.current_tab() == REVIEW_TAB);
        CHECK(std::abs(top_row() - before) <= 2);
    }
}

TEST_CASE(
    "ipad.sheet_across_classes: a sheet that is open turns into a bottom sheet in a Compact window and back into a "
    "card",
    "[ui][app][ipad]")
{
    App app;
    app.ui.set_window_size(QSize(820, 1180));
    app.ui.set_safe_area(IPAD_TOP, IPAD_BOTTOM);
    app.ui.layout();
    QQuickItem* picker = app.need(QStringLiteral("otherPicker"));
    REQUIRE(QMetaObject::invokeMethod(picker, "open"));
    app.play();
    check_centred(app.ui, open_panel(app, QStringLiteral("otherPicker")), 820, 560.0);

    // Split View makes the window narrow: the same sheet is the phone's bottom sheet, the full width, with its grabber.
    app.ui.set_window_size(QSize(507, 1180));
    app.ui.layout();
    REQUIRE(picker->property("isOpen").toBool());
    const QRectF narrow = app.ui.geometry(open_panel(app, QStringLiteral("otherPicker")));
    CHECK(narrow.left() == 0);
    CHECK(narrow.width() == 507);
    CHECK(narrow.bottom() >= 1180);
    CHECK(app.need(QStringLiteral("sheetGrabber"))->isVisible());

    // And wide again: a card in the middle.
    app.ui.set_window_size(QSize(1180, 820));
    app.ui.layout();
    REQUIRE(picker->property("isOpen").toBool());
    check_centred(app.ui, open_panel(app, QStringLiteral("otherPicker")), 1180, 560.0);
    CHECK_FALSE(app.need(QStringLiteral("sheetGrabber"))->isVisible());
    REQUIRE(QMetaObject::invokeMethod(picker, "close"));
    app.play();
    CHECK(app.need(QStringLiteral("shellTabs"))->isEnabled());
}

#include "app_flow_test.moc"

// ---- the keyboard on the phone's window (the bugs of TestFlight build 9) ----
//
// The window covers the whole screen under `Qt.ExpandedClientAreaHint`: the insets are the real ones (iPhone 17: 62 at
// the top, 34 at the bottom) and iOS reports the keyboard rectangle in the window's own coordinates, docked at its
// bottom. The tests above load the window of the offscreen platform, which has no insets and no keyboard, and a test
// that sets a height on a screen cannot see a screen that takes the keyboard from the wrong coordinates.

namespace
{

constexpr double PHONE_TOP = 62.0;
constexpr double PHONE_BOTTOM = 34.0;
constexpr double PHONE_KEYBOARD = 301.0;
constexpr double PHONE_HEIGHT = 874.0;
constexpr double KEYBOARD_TOP = PHONE_HEIGHT - PHONE_KEYBOARD;
/// A large sheet starts 5 pt above the safe area, as the design has it (`Theme.size.sheetTop` is 54 and the safe area
/// 59).
constexpr double SHEET_TOP = PHONE_TOP - 5.0;

/// The text input inside a field of the app: a FormField holds one named `formInput`, and the note composer's field is
/// a TextField itself.
QQuickItem* input_in(App& app, QQuickItem* field)
{
    REQUIRE(field != nullptr);
    QQuickItem* input = app.ui.find_item(QStringLiteral("formInput"), field);
    return input != nullptr ? input : field;
}

/// The person taps a field: it takes the focus, and the keyboard comes up from below the window (the "will show" report
/// of Qt, which has the final size) and arrives.
void focus_field(App& app, QQuickItem* field)
{
    QQuickItem* input = input_in(app, field);
    QMetaObject::invokeMethod(input, "forceActiveFocus");
    app.ui.show_keyboard_starting(PHONE_KEYBOARD);
    app.ui.advance(64ms);
    app.ui.show_keyboard(PHONE_KEYBOARD);
    app.ui.advance(300ms);
}

/// What every screen with a text field must do with the keyboard up: the focused field whole and above the keyboard and
/// not under the status bar; the area that the screen scrolls in down to the top of the keyboard, not a point short of
/// it, and not moved at its top (the bar above it is where it was).
void expect_clear_of_keyboard(App& app, QQuickItem* field, QQuickItem* area, double area_top_before)
{
    QQuickItem* input = input_in(app, field);
    INFO("field " << input->objectName().toStdString() << " of " << field->objectName().toStdString());
    REQUIRE(app.ui.focused_input() == input);
    const QRectF shown = app.ui.geometry(input);
    CHECK(shown.bottom() <= KEYBOARD_TOP);
    CHECK(shown.top() >= PHONE_TOP);
    if (area != nullptr)
    {
        const QRectF where = app.ui.geometry(area);
        CHECK(where.bottom() == KEYBOARD_TOP);
        CHECK(where.top() == area_top_before);
        CHECK(where.top() >= PHONE_TOP);
        CHECK(shown.top() >= where.top());
        CHECK(shown.bottom() <= where.bottom());
    }
}

/// Takes the keyboard down as the platform does when the person is done.
void put_keyboard_away(App& app)
{
    app.ui.hide_keyboard();
    app.ui.advance(100ms);
}

/// The phone's window for an app: the real insets.
void phone(App& app)
{
    app.ui.set_safe_area(PHONE_TOP, PHONE_BOTTOM);
    app.ui.advance(50ms);
}

/// The content area of the editor page that is in view: the pages under it on a stack are hidden.
QQuickItem* shown_page(App& app)
{
    for (QQuickItem* candidate : app.ui.find_items(QStringLiteral("editorPageContent")))
    {
        if (candidate->isVisible())
        {
            return candidate;
        }
    }
    FAIL("no editor page is shown");
    return nullptr;
}

/// A row of a list that may be under the tab bar or off the page: the row's own signal, which a tap sends.
void activate(App& app, const QString& name)
{
    QQuickItem* row = app.need(name);
    REQUIRE(QMetaObject::invokeMethod(row, "activated"));
    app.play();
}

QQuickItem* inside(App& app, const QString& name, QQuickItem* from)
{
    QQuickItem* item = app.ui.find_item(name, from);
    INFO(name.toStdString());
    REQUIRE(item != nullptr);
    return item;
}

} // namespace

TEST_CASE(
    "app.keyboard_details: Today's details ends at the keyboard for each field, from the top of the page and from "
    "the foot, with the bar in place and nothing under the status bar",
    "[ui][app]")
{
    App app;
    phone(app);
    app.tap(QStringLiteral("logHeaderCard"));
    app.play();
    QQuickItem* screen = app.need(QStringLiteral("headerScreen"));
    QQuickItem* scroller = inside(app, QStringLiteral("headerScroller"), screen);
    QQuickItem* nav = inside(app, QStringLiteral("headerNav"), screen);
    const double top_before = app.ui.geometry(scroller).top();
    const double nav_top = app.ui.geometry(nav).top();
    CHECK(nav_top == PHONE_TOP);

    for (const char* name : {"headerUnit", "headerVersion", "headerCommit"})
    {
        for (const double scrolled : {0.0, 1.0})
        {
            CAPTURE(name, scrolled);
            QQuickItem* field = inside(app, QString::fromLatin1(name), screen);
            const double most = scroller->property("contentHeight").toDouble() - scroller->height();
            scroller->setProperty("contentY", -scroller->property("topMargin").toDouble() + scrolled * most);
            app.ui.advance(100ms);
            focus_field(app, field);
            expect_clear_of_keyboard(app, field, scroller, top_before);
            CHECK(app.ui.geometry(nav).top() == nav_top);
            put_keyboard_away(app);
        }
    }

    // The location typed by hand is a field of the page too.
    app.ui.tap(inside(app, QStringLiteral("headerOther"), screen));
    app.play();
    QQuickItem* other = inside(app, QStringLiteral("headerOtherText"), screen);
    focus_field(app, other);
    expect_clear_of_keyboard(app, other, scroller, top_before);
}

TEST_CASE("app.keyboard_version_sheet: the version sheet ends at the keyboard, with both fields whole above it",
          "[ui][app]")
{
    App app;
    phone(app);
    app.fill_header();
    app.tap(QStringLiteral("logHeaderCard"));
    app.play();
    QQuickItem* screen = app.need(QStringLiteral("headerScreen"));
    QQuickItem* sheet = inside(app, QStringLiteral("versionSheet"), screen);
    REQUIRE(QMetaObject::invokeMethod(sheet, "show"));
    app.play();
    QQuickItem* area = sheet->property("contentArea").value<QQuickItem*>();
    REQUIRE(area != nullptr);
    for (const char* name : {"versionTo", "versionCommit"})
    {
        CAPTURE(name);
        QQuickItem* field = inside(app, QString::fromLatin1(name), sheet);
        focus_field(app, field);
        QQuickItem* input = input_in(app, field);
        REQUIRE(app.ui.focused_input() == input);
        CHECK(app.ui.geometry(input).bottom() <= KEYBOARD_TOP);
        CHECK(app.ui.geometry(input).top() >= PHONE_TOP);
        CHECK(app.ui.geometry(area).bottom() == KEYBOARD_TOP);
        // The sheet is shorter, never lifted into the status bar.
        CHECK(app.ui.geometry(inside(app, QStringLiteral("sheetPanel"), sheet)).top() >= SHEET_TOP);
        put_keyboard_away(app);
    }
}

TEST_CASE(
    "app.keyboard_log: the note composer is above the keyboard and the Log screen does not move, and the template "
    "value sheet and the Other picker end at the keyboard",
    "[ui][app]")
{
    App app;
    phone(app);
    app.fill_header();
    QQuickItem* log = app.need(QStringLiteral("logScreen"));
    QQuickItem* card = inside(app, QStringLiteral("logHeaderCard"), log);
    const double card_top = app.ui.geometry(card).top();
    CHECK(card_top >= PHONE_TOP);

    SECTION("the note composer")
    {
        QQuickItem* note = inside(app, QStringLiteral("noteInput"), log);
        focus_field(app, note);
        REQUIRE(app.ui.focused_input() == note);
        CHECK(app.ui.geometry(note).bottom() <= KEYBOARD_TOP);
        CHECK(app.ui.geometry(note).top() >= PHONE_TOP);
        // Nothing is scrolled: the screen is as it was, the card under the Dynamic Island and not behind it.
        CHECK(app.ui.geometry(card).top() == card_top);
    }

    SECTION("the template value sheet")
    {
        std::vector<QQuickItem*> chips = app.ui.find_items(QStringLiteral("chip"), log);
        REQUIRE_FALSE(chips.empty());
        app.ui.tap(chips.front());
        app.play();
        QQuickItem* sheet = app.need(QStringLiteral("logTemplateSheet"));
        REQUIRE(sheet->property("isOpen").toBool());
        QQuickItem* field = inside(app, QStringLiteral("templateValueField"), sheet);
        focus_field(app, field);
        QQuickItem* area = sheet->property("contentArea").value<QQuickItem*>();
        CHECK(app.ui.geometry(input_in(app, field)).bottom() <= KEYBOARD_TOP);
        CHECK(app.ui.geometry(area).bottom() == KEYBOARD_TOP);
        CHECK(app.ui.geometry(inside(app, QStringLiteral("sheetPanel"), sheet)).top() >= SHEET_TOP);
    }

    SECTION("the Other picker's form for a new error type")
    {
        app.tap(QStringLiteral("tile11"));
        app.play();
        QQuickItem* picker = app.need(QStringLiteral("otherPicker"));
        REQUIRE(picker->property("isOpen").toBool());
        app.ui.tap(inside(app, QStringLiteral("pickerAdd"), picker));
        app.play();
        QQuickItem* field = inside(app, QStringLiteral("pickerNewName"), picker);
        focus_field(app, field);
        QQuickItem* area = picker->property("contentArea").value<QQuickItem*>();
        CHECK(app.ui.geometry(input_in(app, field)).bottom() <= KEYBOARD_TOP);
        CHECK(app.ui.geometry(area).bottom() == KEYBOARD_TOP);
        CHECK(app.ui.geometry(inside(app, QStringLiteral("sheetPanel"), picker)).top() >= SHEET_TOP);
    }
}

TEST_CASE("app.keyboard_review: the note of Edit entry is above the keyboard and the sheet ends at it", "[ui][app]")
{
    App app;
    app.fill_header();
    REQUIRE(app.services.tap(role_of(*app.services.root().board(), 0, "typeId").toString()));
    app.ui.settle();
    app.choose_tab(REVIEW_TAB);
    phone(app);
    app.ui.tap(app.need(QStringLiteral("reviewSwipe")));
    app.play();
    QQuickItem* sheet = app.need(QStringLiteral("editSheet"));
    REQUIRE(sheet->property("isOpen").toBool());
    QQuickItem* field = inside(app, QStringLiteral("editNote"), sheet);
    focus_field(app, field);
    QQuickItem* area = sheet->property("contentArea").value<QQuickItem*>();
    CHECK(app.ui.geometry(input_in(app, field)).bottom() <= KEYBOARD_TOP);
    CHECK(app.ui.geometry(area).bottom() == KEYBOARD_TOP);
    CHECK(app.ui.geometry(inside(app, QStringLiteral("sheetPanel"), sheet)).top() >= SHEET_TOP);
}

TEST_CASE("app.keyboard_settings: the tester page, the editors of locations and note templates, and the sheets of the "
          "error types and of a location end at the keyboard",
          "[ui][app]")
{
    App app;
    // The tab is chosen first: the Log screen of the test machine's fonts is taller than the phone's, and its board
    // reaches under the tab bar of the window with its real insets.
    app.choose_tab(SETTINGS_TAB);
    phone(app);
    QQuickItem* settings = app.need(QStringLiteral("settingsScreen"));

    SECTION("the tester page: the page ends at the keyboard, and a field that is clear does not scroll it")
    {
        activate(app, QStringLiteral("settingsTester"));
        QQuickItem* field = inside(app, QStringLiteral("settingsTextField"), settings);
        // The page in view is the last one of the stack: the list under it has a Flickable of the same name.
        const auto flicks = app.ui.find_items(QStringLiteral("settingsFlickable"), settings);
        REQUIRE_FALSE(flicks.empty());
        QQuickItem* flick = flicks.back();
        const double top_before = app.ui.geometry(flick).top();
        focus_field(app, field);
        CHECK(app.ui.geometry(flick).bottom() == KEYBOARD_TOP);
        CHECK(app.ui.geometry(flick).top() == top_before);
        CHECK(app.ui.geometry(input_in(app, field)).bottom() <= KEYBOARD_TOP);
        CHECK(app.ui.geometry(input_in(app, field)).top() >= PHONE_TOP);
        // The title bar of the page is where it was: nothing scrolled.
        CHECK(flick->property("contentY").toDouble() == 0.0);
    }

    SECTION("the locations editor, and the sheet that renames a location")
    {
        activate(app, QStringLiteral("settingsLocations"));
        QQuickItem* page = shown_page(app);
        const double top_before = app.ui.geometry(page).top();
        QQuickItem* field = inside(app, QStringLiteral("newLocationField"), page);
        focus_field(app, field);
        expect_clear_of_keyboard(app, field, page, top_before);
        put_keyboard_away(app);

        app.ui.tap(app.ui.find_items(QStringLiteral("locationRow"), page).front());
        app.play();
        QQuickItem* rename = app.need(QStringLiteral("renameField"));
        focus_field(app, rename);
        QQuickItem* sheet = app.ui.find_item(QStringLiteral("sheetPanel"));
        REQUIRE(sheet != nullptr);
        CHECK(app.ui.geometry(input_in(app, rename)).bottom() <= KEYBOARD_TOP);
        CHECK(app.ui.geometry(sheet).top() >= SHEET_TOP);
    }

    SECTION("the note template editor")
    {
        activate(app, QStringLiteral("settingsTemplates"));
        REQUIRE(QMetaObject::invokeMethod(app.ui.find_items(QStringLiteral("templateRow")).front(), "activated"));
        app.play();
        QQuickItem* page = shown_page(app);
        const double top_before = app.ui.geometry(page).top();
        for (const char* name : {"nameField", "promptField", "patternField"})
        {
            CAPTURE(name);
            QQuickItem* field = inside(app, QString::fromLatin1(name), page);
            focus_field(app, field);
            expect_clear_of_keyboard(app, field, page, top_before);
            put_keyboard_away(app);
        }
    }

    SECTION("the sheet of a new error type")
    {
        activate(app, QStringLiteral("settingsErrorTypes"));
        app.ui.tap(app.ui.find_items(QStringLiteral("addRow")).front());
        app.play();
        QQuickItem* field = app.need(QStringLiteral("nameField"));
        focus_field(app, field);
        QQuickItem* sheet = app.ui.find_item(QStringLiteral("sheetPanel"));
        REQUIRE(sheet != nullptr);
        CHECK(app.ui.geometry(input_in(app, field)).bottom() <= KEYBOARD_TOP);
        CHECK(app.ui.geometry(sheet).top() >= SHEET_TOP);
    }
}

TEST_CASE("app.keyboard_first_launch: setting up by hand ends the page at the keyboard, with Continue just above it",
          "[ui][app]")
{
    App app(false);
    phone(app);
    app.tap(QStringLiteral("manualCard"));
    app.play();
    QQuickItem* page = shown_page(app);
    const double top_before = app.ui.geometry(page).top();
    for (const char* name : {"testerField", "prefixField"})
    {
        CAPTURE(name);
        QQuickItem* field = inside(app, QString::fromLatin1(name), page);
        focus_field(app, field);
        expect_clear_of_keyboard(app, field, page, top_before);
        // Continue is above the keyboard and is not pushed past it.
        QQuickItem* proceed = inside(app, QStringLiteral("continueButton"), page);
        CHECK(app.ui.geometry(proceed).bottom() <= KEYBOARD_TOP);
        put_keyboard_away(app);
    }
}

// ---- the keyboard does not stay (build 9: it stayed over the Log screen after Today's details was left) ----
//
// A field has the focus and the keyboard is up. Leaving the page, changing the tab or dismissing the sheet that holds
// the field must end the typing: no text field keeps the focus, the keyboard goes, and what was typed is saved by the
// field's own focus change. The rig's keyboard goes only when the app puts it away (`Keyboard.hide()`), as the phone's
// does not go by itself when the focus moves to something that takes no text, so a keyboard that is still up is a
// failure of the app.

namespace
{

/// The first item with this name that is shown (a page on a stack that is under another is hidden).
QQuickItem* shown_item(App& app, const QString& name)
{
    for (QQuickItem* candidate : app.ui.find_items(name))
    {
        if (candidate->isVisible() && candidate->width() > 0)
        {
            return candidate;
        }
    }
    FAIL("nothing named " << name.toStdString() << " is shown");
    return nullptr;
}

void expect_no_typing(App& app)
{
    CHECK(app.ui.focused_input() == nullptr);
    CHECK_FALSE(app.ui.keyboard_up());
}

QString unit_text(App& app)
{
    return app.services.root().session()->property("unitText").toString();
}

} // namespace

TEST_CASE("app.keyboard_back: going back from Today's details puts the keyboard away, for a field of digits and for a "
          "text field, and saves what was typed",
          "[ui][app]")
{
    App app;
    app.tap(QStringLiteral("logHeaderCard"));
    app.play();
    QQuickItem* screen = app.need(QStringLiteral("headerScreen"));

    SECTION("the unit number, which has the number pad")
    {
        QQuickItem* field = inside(app, QStringLiteral("headerUnit"), screen);
        focus_field(app, field);
        app.ui.type(QStringLiteral("27"));
        app.ui.advance(16ms);
        REQUIRE(app.ui.keyboard_up());
        app.ui.tap(inside(app, QStringLiteral("navLeading"), screen));
        app.play();
        CHECK(app.shown(QStringLiteral("logScreen")));
        expect_no_typing(app);
        CHECK(app.ui.keyboard_hides() >= 1);
        app.ui.settle();
        CHECK(unit_text(app).contains(QStringLiteral("27")));
    }

    SECTION("the commit, which has the letters")
    {
        QQuickItem* field = inside(app, QStringLiteral("headerCommit"), screen);
        focus_field(app, field);
        app.ui.type(QStringLiteral("a1b2c3d"));
        app.ui.advance(16ms);
        REQUIRE(app.ui.keyboard_up());
        app.ui.tap(inside(app, QStringLiteral("navLeading"), screen));
        app.play();
        CHECK(app.shown(QStringLiteral("logScreen")));
        expect_no_typing(app);
    }
}

TEST_CASE(
    "app.keyboard_picker: a row that opens a sheet ends the typing in the field beside it, and the sheet gives the "
    "focus back to the row and never to the field",
    "[ui][app]")
{
    App app;
    app.tap(QStringLiteral("logHeaderCard"));
    app.play();
    QQuickItem* screen = app.need(QStringLiteral("headerScreen"));
    QQuickItem* unit = inside(app, QStringLiteral("headerUnit"), screen);
    QQuickItem* row = inside(app, QStringLiteral("headerEnvironment"), screen);

    // The sequence of the owner: type the unit, pick an environment, go back.
    focus_field(app, unit);
    app.ui.type(QStringLiteral("27"));
    app.ui.advance(16ms);
    REQUIRE(app.ui.keyboard_up());

    // Tapping the row ends the typing before the sheet is up: the field is saved and the keyboard goes.
    app.ui.tap(row);
    app.ui.advance(16ms);
    CHECK(app.ui.focused_input() == nullptr);
    CHECK_FALSE(app.ui.keyboard_up());
    app.ui.settle();
    CHECK(unit_text(app).contains(QStringLiteral("27")));
    app.play();
    QQuickItem* sheet = inside(app, QStringLiteral("environmentSheet"), screen);
    REQUIRE(sheet->property("isOpen").toBool());
    expect_no_typing(app);

    // Prod is picked and the sheet closes: the number pad does not come back, and the focus is on the row that opened
    // it.
    app.ui.tap(inside(app, QStringLiteral("environment_prod"), sheet));
    app.play();
    CHECK_FALSE(sheet->property("isOpen").toBool());
    expect_no_typing(app);
    CHECK(row->hasActiveFocus());
    CHECK(inside(app, QStringLiteral("headerEnvironment"), screen)->property("value").toString() ==
          QStringLiteral("prod"));

    // Back to Log: still nothing up.
    app.ui.tap(inside(app, QStringLiteral("navLeading"), screen));
    app.play();
    CHECK(app.shown(QStringLiteral("logScreen")));
    expect_no_typing(app);
}

TEST_CASE("app.keyboard_tabs: changing the tab, and pushing or popping a page, puts the keyboard away", "[ui][app]")
{
    App app;

    SECTION("a tab change while a field of Settings has the focus")
    {
        app.choose_tab(SETTINGS_TAB);
        activate(app, QStringLiteral("settingsTester"));
        QQuickItem* field =
            inside(app, QStringLiteral("settingsTextField"), app.need(QStringLiteral("settingsScreen")));
        focus_field(app, field);
        REQUIRE(app.ui.keyboard_up());
        app.choose_tab(LOG_TAB);
        expect_no_typing(app);
    }

    SECTION("Back of a Settings editor, with the new location being typed")
    {
        app.choose_tab(SETTINGS_TAB);
        activate(app, QStringLiteral("settingsLocations"));
        QQuickItem* page = shown_page(app);
        focus_field(app, inside(app, QStringLiteral("newLocationField"), page));
        REQUIRE(app.ui.keyboard_up());
        app.ui.tap(shown_item(app, QStringLiteral("navLeading")));
        app.play();
        expect_no_typing(app);
    }

    SECTION("the note being typed on Log, and Today's details opened from the card")
    {
        focus_field(app, app.need(QStringLiteral("noteInput")));
        REQUIRE(app.ui.keyboard_up());
        app.tap(QStringLiteral("logHeaderCard"));
        app.play();
        CHECK(app.shown(QStringLiteral("headerScreen")));
        expect_no_typing(app);
    }

    SECTION("the editor of a note template, popped back to its list")
    {
        app.choose_tab(SETTINGS_TAB);
        activate(app, QStringLiteral("settingsTemplates"));
        REQUIRE(QMetaObject::invokeMethod(app.ui.find_items(QStringLiteral("templateRow")).front(), "activated"));
        app.play();
        focus_field(app, inside(app, QStringLiteral("nameField"), shown_page(app)));
        REQUIRE(app.ui.keyboard_up());
        app.ui.tap(shown_item(app, QStringLiteral("navLeading")));
        app.play();
        expect_no_typing(app);
    }
}

TEST_CASE(
    "app.keyboard_sheets: dismissing a sheet with a field in it puts the keyboard away and does not give the focus to "
    "a field under it",
    "[ui][app]")
{
    App app;
    // The real insets: the sheet starts at the status bar, so the scrim is there to be tapped over it.
    phone(app);
    app.fill_header();
    app.tap(QStringLiteral("logHeaderCard"));
    app.play();
    QQuickItem* screen = app.need(QStringLiteral("headerScreen"));
    QQuickItem* version = inside(app, QStringLiteral("headerVersion"), screen);

    // The version field has the focus, and the check mark beside it opens the sheet, which has fields of its own.
    focus_field(app, version);
    QQuickItem* sheet = inside(app, QStringLiteral("versionSheet"), screen);
    REQUIRE(QMetaObject::invokeMethod(sheet, "show"));
    app.play();
    focus_field(app, inside(app, QStringLiteral("versionTo"), sheet));
    REQUIRE(app.ui.keyboard_up());

    SECTION("Cancel")
    {
        app.ui.tap(inside(app, QStringLiteral("navLeading"), sheet));
        app.ui.advance(1000ms);
    }

    SECTION("a tap on the scrim")
    {
        QQuickItem* scrim = inside(app, QStringLiteral("sheetScrim"), sheet);
        app.ui.tap(scrim, QPointF(scrim->width() / 2, 20));
        app.ui.advance(1000ms);
    }

    SECTION("close()")
    {
        REQUIRE(QMetaObject::invokeMethod(sheet, "close"));
        app.ui.advance(1000ms);
    }

    CHECK_FALSE(sheet->property("isOpen").toBool());
    expect_no_typing(app);
    CHECK_FALSE(version->property("hasFocus").toBool());
}

// ---- the in-app help (Stage 10, 10.6) ----

namespace
{

/// The topics of HelpTopics, in the order of the Quick help list.
const QStringList HELP_TOPIC_IDS{QStringLiteral("logging"),   QStringLiteral("board"),   QStringLiteral("errorTypes"),
                                 QStringLiteral("templates"), QStringLiteral("details"), QStringLiteral("setupFile"),
                                 QStringLiteral("review")};

/// The accessible names of the help buttons on screen: those of a title bar and the one of Review.
QStringList help_buttons(App& app)
{
    QStringList names;
    for (const char* object : {"navHelp", "reviewHelp"})
    {
        for (QQuickItem* item : app.ui.find_items(QString::fromLatin1(object)))
        {
            if (item->isVisible() && item->width() > 0)
            {
                names.append(item->property("accessibleName").toString());
            }
        }
    }
    return names;
}

QQuickItem* the_help_button(App& app)
{
    for (const char* object : {"navHelp", "reviewHelp"})
    {
        for (QQuickItem* item : app.ui.find_items(QString::fromLatin1(object)))
        {
            if (item->isVisible() && item->width() > 0)
            {
                return item;
            }
        }
    }
    FAIL("no help button is on screen");
    return nullptr;
}

/// Taps the help button that is on screen; the heading of the sheet it opens.
QString open_help(App& app)
{
    app.ui.tap(the_help_button(app));
    app.play();
    QQuickItem* sheet = app.need(QStringLiteral("helpSheet"));
    CHECK(sheet->property("isOpen").toBool());
    return sheet->property("heading").toString();
}

void close_help(App& app)
{
    QQuickItem* sheet = app.need(QStringLiteral("helpSheet"));
    REQUIRE(QMetaObject::invokeMethod(sheet, "close"));
    app.play();
    CHECK_FALSE(sheet->property("isOpen").toBool());
}

/// The paragraphs of the open help sheet, in the order they are laid out.
QStringList help_paragraphs(App& app)
{
    QStringList texts;
    QQuickItem* column = app.need(QStringLiteral("helpParagraphs"));
    for (QQuickItem* child : column->childItems())
    {
        const QString text = child->property("text").toString();
        if (!text.isEmpty())
        {
            texts.append(text);
        }
    }
    return texts;
}

} // namespace

TEST_CASE("help.entry_points: every screen of the entry point table has its help button, named, and it opens its topic",
          "[ui][help]")
{
    App app;
    app.fill_header();

    app.choose_tab(SETTINGS_TAB);
    CHECK(help_buttons(app) == QStringList{QStringLiteral("Help with the board layout")});
    CHECK(open_help(app) == QStringLiteral("Setting up the board"));
    close_help(app);

    struct Page
    {
        const char* row;
        const char* button;
        const char* heading;
    };
    for (const Page& page :
         {Page{"settingsErrorTypes", "Help with error types", "Error types"},
          Page{"settingsTemplates", "Help with note templates", "Note templates"},
          Page{"settingsImportExport", "Help with importing a setup file", "Import or export a setup file"}})
    {
        CAPTURE(page.row);
        activate(app, QString::fromLatin1(page.row));
        CHECK(help_buttons(app) == QStringList{QString::fromUtf8(page.button)});
        CHECK(open_help(app) == QString::fromUtf8(page.heading));
        close_help(app);
        // The tab, tapped again, goes back to the list.
        app.choose_tab(SETTINGS_TAB);
    }

    // Today's details, from the Log screen.
    app.choose_tab(LOG_TAB);
    app.tap(QStringLiteral("logHeaderCard"));
    app.play();
    CHECK(help_buttons(app) == QStringList{QString::fromUtf8("Help with today’s details")});
    CHECK(open_help(app) == QString::fromUtf8("Today’s details"));
    close_help(app);
    REQUIRE(QMetaObject::invokeMethod(app.need(QStringLiteral("headerScreen")), "leave"));
    app.play();

    // Review.
    app.choose_tab(REVIEW_TAB);
    CHECK(help_buttons(app) == QStringList{QStringLiteral("Help with review and sharing")});
    CHECK(open_help(app) == QStringLiteral("Review and sharing"));
    close_help(app);
}

TEST_CASE(
    "help.import_errors: a refused file has a help button and the \"How to correct a setup file\" row, which opens "
    "the guide",
    "[ui][help]")
{
    App app;
    app.add_file("broken.json", "{ this is not a setup file");
    app.choose_tab(SETTINGS_TAB);
    app.choose_to_open(QStringLiteral("broken.json"), QStringLiteral("broken.json"));
    QQuickItem* errors = app.need(QStringLiteral("importErrors"));
    REQUIRE(app.shown(QStringLiteral("importErrors")));

    QQuickItem* help = app.ui.find_item(QStringLiteral("navHelp"), errors);
    REQUIRE(help != nullptr);
    CHECK(help->property("accessibleName").toString() == QStringLiteral("Help with importing a setup file"));
    app.ui.tap(help);
    app.play();
    QQuickItem* sheet = app.need(QStringLiteral("helpSheet"));
    CHECK(sheet->property("isOpen").toBool());
    CHECK(sheet->property("heading").toString() == QStringLiteral("Import or export a setup file"));
    // The sheet is over the import screen, and closing it leaves the screen as it was.
    close_help(app);
    CHECK(app.shown(QStringLiteral("importErrors")));

    QQuickItem* row = app.ui.find_item(QStringLiteral("fixGuideRow"), errors);
    REQUIRE(row != nullptr);
    CHECK(row->property("text").toString() == QStringLiteral("How to correct a setup file"));
    CHECK(app.url_opener->property("opened").toList().isEmpty());
    REQUIRE(QMetaObject::invokeMethod(row, "activated"));
    const QVariantList opened = app.url_opener->property("opened").toList();
    REQUIRE(opened.size() == 1);
    CHECK(opened.at(0).toString().startsWith(QStringLiteral("https://")));
    CHECK(opened.at(0).toString().endsWith(QStringLiteral("/guide/setup-file/#when-the-app-refuses-a-file")));
}

TEST_CASE("help.sheet: a topic reads in order, \"Read more\" asks for its guide section, and Done closes it",
          "[ui][help]")
{
    App app;
    app.choose_tab(SETTINGS_TAB);
    REQUIRE(open_help(app) == QStringLiteral("Setting up the board"));

    const QStringList paragraphs = help_paragraphs(app);
    REQUIRE(paragraphs.size() == 5);
    CHECK(paragraphs.at(0).contains(QStringLiteral("11 tiles")));
    CHECK(paragraphs.at(4).contains(QStringLiteral("Other")));

    QQuickItem* sheet = app.need(QStringLiteral("helpSheet"));
    QQuickItem* read_more = app.need(QStringLiteral("helpReadMore"));
    const std::vector<Node> read_more_tree = app.ui.tree(read_more);
    REQUIRE_FALSE(read_more_tree.empty());
    CHECK(read_more_tree.front().m_Name == QStringLiteral("Read more in the guide"));
    CHECK(read_more_tree.front().m_InAccessibleTree);
    CHECK(app.need(QStringLiteral("helpOfflineNote"))->property("text").toString() ==
          QStringLiteral("The guide opens in your browser. You can read this help without a connection."));

    // Nothing is opened until "Read more" is asked for, and then the opener gets the topic's address, once.
    CHECK(app.url_opener->property("opened").toList().isEmpty());
    app.ui.tap(read_more);
    app.play();
    const QVariantList opened = app.url_opener->property("opened").toList();
    REQUIRE(opened.size() == 1);
    CHECK(opened.at(0).toString().startsWith(QStringLiteral("https://")));
    CHECK(opened.at(0).toString().endsWith(QStringLiteral("/guide/setup/#your-board")));

    // Done closes the sheet.
    app.ui.tap(app.ui.find_item(QStringLiteral("navTrailing"), app.need(QStringLiteral("helpBar"))));
    app.play();
    CHECK_FALSE(sheet->property("isOpen").toBool());
    CHECK(app.url_opener->property("opened").toList().size() == 1);

    // An id that is not a topic opens nothing.
    REQUIRE(QMetaObject::invokeMethod(sheet, "show", Q_ARG(QString, QStringLiteral("noSuchTopic"))));
    app.play();
    CHECK_FALSE(sheet->property("isOpen").toBool());
}

TEST_CASE(
    "help.sheet_large: at the largest text size the sheet stays inside the window, the text scrolls and the button is "
    "reachable",
    "[ui][help]")
{
    App app;
    app.bridge.set_text_scale(3.0);
    app.ui.advance(50ms);
    app.choose_tab(SETTINGS_TAB);
    {
        QQuickItem* button = the_help_button(app);
        const QRectF at = button->mapRectToScene(QRectF(0, 0, button->width(), button->height()));
        CAPTURE(at.x(), at.y(), at.width(), at.height(), app.shell->width(), app.shell->height());
        const QPointF centre = at.center();
        QStringList under;
        for (const Node& node : app.ui.tree())
        {
            if (node.m_Visible && node.m_Interactive && node.m_Rect.contains(centre))
            {
                under.append(node.m_ObjectName + QLatin1Char('/') + node.m_TypeName);
            }
        }
        QStringList open_sheets;
        for (const Node& node : app.ui.tree())
        {
            if (node.m_Item != nullptr && node.m_Item->property("isOpen").toBool())
            {
                open_sheets.append(node.m_ObjectName + QLatin1Char('/') + node.m_TypeName);
            }
        }
        CAPTURE(under.join(QStringLiteral(", ")).toStdString(), open_sheets.join(QStringLiteral(", ")).toStdString());
        REQUIRE(open_help(app) == QStringLiteral("Setting up the board"));
    }

    QQuickItem* sheet = app.need(QStringLiteral("helpSheet"));
    QQuickItem* panel = app.ui.find_item(QStringLiteral("sheetPanel"), sheet);
    REQUIRE(panel != nullptr);
    const QRectF window(0, 0, sheet->width(), sheet->height());
    const QRectF panel_rect = panel->mapRectToScene(QRectF(0, 0, panel->width(), panel->height()));
    CHECK(panel_rect.top() >= 0);
    CHECK(panel_rect.left() >= 0);
    CHECK(panel_rect.right() <= window.right() + 0.5);

    // The paragraphs are in a Flickable that scrolls, and "Read more in the guide" stays on screen below it.
    QQuickItem* flick = app.need(QStringLiteral("helpFlickable"));
    CHECK(flick->property("contentHeight").toDouble() > flick->height());
    QQuickItem* read_more = app.need(QStringLiteral("helpReadMore"));
    const QRectF button = read_more->mapRectToScene(QRectF(0, 0, read_more->width(), read_more->height()));
    CHECK(button.bottom() <= window.bottom() + 0.5);
    CHECK(button.top() >= panel_rect.top());
    CHECK(button.height() >= 44.0);
    // No paragraph is wider than the sheet.
    for (QQuickItem* child : app.need(QStringLiteral("helpParagraphs"))->childItems())
    {
        CHECK(child->width() <= panel->width());
    }
}

TEST_CASE("help.settings_group: the Help group lists Quick help and the three online rows, which open the site",
          "[ui][help]")
{
    App app;
    app.choose_tab(SETTINGS_TAB);

    for (const char* row : {"settingsQuickHelp", "settingsUserGuide", "settingsSupport", "settingsPrivacy"})
    {
        CAPTURE(row);
        REQUIRE(app.ui.find_item(QString::fromLatin1(row)) != nullptr);
    }
    CHECK(app.need(QStringLiteral("settingsHelpGroup"))->property("title").toString() == QStringLiteral("Help"));
    // The online rows say so to a screen reader.
    CHECK(app.need(QStringLiteral("settingsUserGuide"))->property("accessibleName").toString() ==
          QStringLiteral("User guide, opens in your browser"));
    CHECK(app.need(QStringLiteral("settingsSupport"))->property("accessibleName").toString() ==
          QStringLiteral("Support, opens in your browser"));
    CHECK(app.need(QStringLiteral("settingsPrivacy"))->property("accessibleName").toString() ==
          QStringLiteral("Privacy, opens in your browser"));

    CHECK(app.url_opener->property("opened").toList().isEmpty());
    activate(app, QStringLiteral("settingsUserGuide"));
    activate(app, QStringLiteral("settingsSupport"));
    activate(app, QStringLiteral("settingsPrivacy"));
    const QVariantList opened = app.url_opener->property("opened").toList();
    REQUIRE(opened.size() == 3);
    const QString guide = opened.at(0).toString();
    CHECK(guide.endsWith(QStringLiteral("/guide/")));
    const QString site = guide.chopped(QStringLiteral("guide/").size());
    CHECK(site.startsWith(QStringLiteral("https://")));
    CHECK(site.endsWith(QLatin1Char('/')));
    CHECK(opened.at(1).toString() == site + QStringLiteral("support/"));
    CHECK(opened.at(2).toString() == site + QStringLiteral("privacy/"));

    // Quick help is a list of the topics, and a row opens the sheet of that topic.
    activate(app, QStringLiteral("settingsQuickHelp"));
    for (const QString& id : HELP_TOPIC_IDS)
    {
        CAPTURE(id);
        CHECK(app.ui.find_item(QStringLiteral("quickHelp_") + id) != nullptr);
    }
    activate(app, QStringLiteral("quickHelp_review"));
    QQuickItem* sheet = app.need(QStringLiteral("helpSheet"));
    CHECK(sheet->property("isOpen").toBool());
    CHECK(sheet->property("heading").toString() == QStringLiteral("Review and sharing"));
    // Closing it leaves the list as it was.
    close_help(app);
    CHECK(app.shown(QStringLiteral("quickHelp_review")));
}

TEST_CASE(
    "help.offline: every topic shows from the text in the app, and the browser is not asked for until \"Read more\"",
    "[ui][help]")
{
    App app;
    QQuickItem* sheet = app.need(QStringLiteral("helpSheet"));
    for (const QString& id : HELP_TOPIC_IDS)
    {
        CAPTURE(id);
        REQUIRE(QMetaObject::invokeMethod(sheet, "show", Q_ARG(QString, id)));
        app.play();
        CHECK(sheet->property("isOpen").toBool());
        CHECK_FALSE(sheet->property("heading").toString().isEmpty());
        const QStringList paragraphs = help_paragraphs(app);
        CHECK(paragraphs.size() >= 2);
        CHECK(paragraphs.size() <= 5);
        for (const QString& paragraph : paragraphs)
        {
            CHECK_FALSE(paragraph.trimmed().isEmpty());
        }
        close_help(app);
    }
    CHECK(app.url_opener->property("opened").toList().isEmpty());
}

TEST_CASE("help.first_run_tip_shell: the shell gives the Log screen the state of the tip, and Close is remembered",
          "[ui][help]")
{
    App app(true, false);
    app.with_help();
    app.load();
    QQuickItem* tip = app.need(QStringLiteral("logFirstRunTip"));
    CHECK(tip->isVisible());
    CHECK(app.help->property("shownCalls").toInt() >= 1);
    app.ui.tap(app.ui.find_item(QStringLiteral("tipClose"), tip));
    app.play();
    CHECK(app.help->property("closeCalls").toInt() == 1);
    CHECK(app.ui.find_item(QStringLiteral("logFirstRunTip")) == nullptr);

    // Leaving the Log tab and coming back does not bring it back.
    CHECK_FALSE(app.help->property("tipOpen").toBool());
    app.choose_tab(SETTINGS_TAB);
    app.choose_tab(LOG_TAB);
    CHECK(app.ui.find_item(QStringLiteral("logFirstRunTip")) == nullptr);
}

// ---- What's New ----

TEST_CASE("whats_new.shell: after an update the sheet opens over the board once, and Done leaves the board",
          "[ui][app][whats_new]")
{
    App app(true, false);
    app.with_whats_new(true);
    app.load();
    app.play();
    CHECK(app.whats_new_open());
    CHECK(app.current_tab() == LOG_TAB);
    CHECK(app.whats_new->property("seenCalls").toInt() == 1);

    QQuickItem* bar = app.need(QStringLiteral("whatsNewBar"));
    app.ui.tap(app.ui.find_item(QStringLiteral("navTrailing"), bar));
    app.play();
    CHECK_FALSE(app.whats_new_open());

    // Leaving the board and coming back does not bring it back.
    app.choose_tab(SETTINGS_TAB);
    app.choose_tab(LOG_TAB);
    CHECK_FALSE(app.whats_new_open());
}

TEST_CASE("whats_new.shell: with nothing new the app opens on the board, and without the state it is not there",
          "[ui][app][whats_new]")
{
    App app(true, false);
    SECTION("seen before")
    {
        app.with_whats_new(false);
    }
    SECTION("no state") {}
    app.load();
    app.play();
    CHECK_FALSE(app.whats_new_open());
    CHECK(app.shown(QStringLiteral("logScreen")));
}

TEST_CASE("whats_new.shell: a new install does not get the sheet, on the first launch or after the setup",
          "[ui][app][whats_new]")
{
    App app(false, false);
    app.with_whats_new(true);
    app.load();
    app.play();
    CHECK(app.shown(QStringLiteral("importCard")));
    CHECK_FALSE(app.whats_new_open());
    CHECK(app.whats_new->property("seenCalls").toInt() >= 1);

    app.services.import_sample_configuration();
    app.ui.settle();
    app.play();
    REQUIRE(app.shown(QStringLiteral("logScreen")));
    CHECK_FALSE(app.whats_new_open());
}

TEST_CASE("whats_new.shell: the sheet waits for the answer to the new-day alert", "[ui][app][whats_new]")
{
    App app(true, false);
    app.fill_header();
    REQUIRE(app.services.tap(role_of(*app.services.root().board(), 0, "typeId").toString()));
    app.ui.settle();
    app.services.go_to(8, 8, 5);
    app.services.day().check();
    app.ui.settle();
    REQUIRE(app.services.day().prompt_visible());
    app.with_whats_new(true);
    app.load();
    app.play();
    CHECK_FALSE(app.whats_new_open());

    app.ui.tap(app.ui.find_item(QStringLiteral("alertConfirm"), app.need(QStringLiteral("newDay"))));
    app.ui.settle();
    app.play();
    CHECK_FALSE(app.services.day().prompt_visible());
    CHECK(app.whats_new_open());
}

TEST_CASE("whats_new.shell: the Version row of the About page opens the changelog", "[ui][app][whats_new]")
{
    App app(true, false);
    app.with_whats_new(false);
    app.load();
    app.open_changelog();
    CHECK(app.shown(QStringLiteral("changelogNotes")));
    CHECK_FALSE(app.whats_new_open());
    CHECK(app.ui.find_items(QStringLiteral("releaseVersion")).size() >= 2);
}

// ---- the second board (Stage 14, package I-5) ----

namespace
{

const QStringList FIVE_TABS = {QStringLiteral("tabLog"), QStringLiteral("tabInteractions"), QStringLiteral("tabReview"),
                               QStringLiteral("tabHistory"), QStringLiteral("tabSettings")};

/// The shell's tab number (not the place in the bar): 0 Log or Errors, 1 Review, 2 History, 3 Settings, 4 Interactions.
int shell_tab(App& app)
{
    return app.shell->property("currentTab").toInt();
}

constexpr int INTERACTIONS_TAB = 4;

/// Scrolls the Settings list up until the row shows, and returns the row.
QQuickItem* reveal_in_settings(App& app, const QString& row_name)
{
    QQuickItem* screen = app.need(QStringLiteral("settingsScreen"));
    for (int attempt = 0; attempt < 6; ++attempt)
    {
        QQuickItem* row = app.ui.find_item(row_name);
        if (row != nullptr && app.ui.geometry(row).bottom() < app.ui.geometry(screen).bottom() - 4)
        {
            break;
        }
        app.ui.swipe(screen, QPointF(200, 600), QPointF(200, 150));
        app.play();
    }
    return app.need(row_name);
}

} // namespace

TEST_CASE("shell.five_tabs: Errors, Interactions, Review, History and Settings in order, on the phone and the iPad",
          "[ui][app][shell]")
{
    App app(true, false);
    app.with_boards(true);
    app.load();
    SECTION("phone: five equal tabs across the width, in order")
    {
        double left = 0;
        for (const QString& name : FIVE_TABS)
        {
            CAPTURE(name.toStdString());
            const QRectF rect = app.ui.geometry(app.need(name));
            CHECK(rect.left() == left);
            CHECK(rect.width() == 402.0 / 5);
            left += rect.width();
        }
        const auto label_of = [&app](const QString& name)
        {
            for (const Node& node : app.ui.tree(app.need(name)))
            {
                if (node.m_Item->inherits("QQuickText"))
                {
                    return node.m_Item->property("text").toString();
                }
            }
            return QString();
        };
        CHECK(label_of(QStringLiteral("tabLog")) == QStringLiteral("Errors"));
        CHECK(label_of(QStringLiteral("tabInteractions")) == QStringLiteral("Observations"));
        CHECK(label_of(QStringLiteral("tabReview")) == QStringLiteral("Review"));
    }
    SECTION("iPad compact (a narrow window): the tabs share the whole bar")
    {
        app.ui.set_window_size(QSize(507, 1180));
        app.ui.set_safe_area(IPAD_TOP, IPAD_BOTTOM);
        CHECK(app.ui.geometry(app.need(QStringLiteral("tabLog"))).left() == 0);
        CHECK(app.ui.geometry(app.need(QStringLiteral("tabSettings"))).right() == 507);
        CHECK(app.ui.geometry(app.need(QStringLiteral("tabInteractions"))).left() > 0);
    }
    SECTION("iPad regular: five tabs in the log column, still in order")
    {
        app.ui.set_window_size(QSize(820, 1180));
        app.ui.set_safe_area(IPAD_TOP, IPAD_BOTTOM);
        const QRectF first = app.ui.geometry(app.need(QStringLiteral("tabLog")));
        const QRectF last = app.ui.geometry(app.need(QStringLiteral("tabSettings")));
        CHECK(first.left() > 0);
        CHECK(last.right() < 820);
        double previous = first.left();
        for (const QString& name : FIVE_TABS)
        {
            const QRectF rect = app.ui.geometry(app.need(name));
            CHECK(rect.left() >= previous);
            previous = rect.left();
            CHECK(rect.width() == first.width());
        }
    }
}

TEST_CASE("shell.default_off: with the second board off the shell is the shell of v1", "[ui][app][shell]")
{
    SECTION("no state given (an upgrade of the app that has none): four tabs, Log first")
    {
        App app;
        CHECK_FALSE(app.shown(QStringLiteral("tabInteractions")));
        CHECK(app.shown(QStringLiteral("tabLog")));
        CHECK(app.shown(QStringLiteral("logScreen")));
        CHECK(app.need(QStringLiteral("shellTabBar"))->property("interactionsEnabled").toBool() == false);
        app.choose_tab(SETTINGS_TAB);
        CHECK_FALSE(app.shown(QStringLiteral("settingsSecondBoardRow")));
    }
    SECTION("the state is there and off: four tabs, the first one is Log, the row is off")
    {
        App app(true, false);
        app.with_boards(false);
        app.load();
        CHECK_FALSE(app.shown(QStringLiteral("tabInteractions")));
        double left = 0;
        for (const QString& name : {QStringLiteral("tabLog"), QStringLiteral("tabReview"), QStringLiteral("tabHistory"),
                                    QStringLiteral("tabSettings")})
        {
            const QRectF rect = app.ui.geometry(app.need(name));
            CHECK(rect.left() == left);
            CHECK(rect.width() == 402.0 / 4);
            left += rect.width();
        }
        // There is no title strip and no interactions card on the Log screen.
        CHECK_FALSE(app.shown(QStringLiteral("interactionsStrip")));
        CHECK(app.shown(QStringLiteral("logBoard")));
        app.choose_tab(SETTINGS_TAB);
        QQuickItem* row = reveal_in_settings(app, QStringLiteral("settingsSecondBoardRow"));
        CHECK(row->property("checked").toBool() == false);
    }
}

TEST_CASE("shell.new_install: the first launch has the second board on, and a set-up app keeps what it had",
          "[ui][app][shell]")
{
    SECTION("not set up: the shell says that the install is new")
    {
        App app(false, false);
        app.with_boards(false);
        app.load();
        CHECK(app.shown(QStringLiteral("firstLaunch")));
        CHECK(app.boards->property("newInstalls").toInt() == 1);
        CHECK(app.boards->property("interactionsEnabled").toBool());
        // The setup is done: the five tabs are there, and the app is on Errors.
        app.services.import_sample_configuration();
        app.ui.settle();
        app.play();
        CHECK(app.shown(QStringLiteral("tabInteractions")));
        CHECK(shell_tab(app) == 0);
    }
    SECTION("set up already, as after an update: nothing is said, and the board stays off")
    {
        App app(true, false);
        app.with_boards(false);
        app.load();
        CHECK(app.boards->property("newInstalls").toInt() == 0);
        CHECK_FALSE(app.shown(QStringLiteral("tabInteractions")));
    }
}

TEST_CASE("shell.back_label: Back on Today's details has the name of the tab it goes to", "[ui][app][shell]")
{
    const bool second_board = GENERATE(false, true);
    CAPTURE(second_board);
    App app(true, false);
    app.with_boards(second_board);
    app.load();
    app.tap(QStringLiteral("logHeaderCard"));
    app.play();
    CHECK(app.need(QStringLiteral("headerNav"))->property("leadingText").toString() ==
          (second_board ? QStringLiteral("Errors") : QStringLiteral("Log")));
}

TEST_CASE("shell.last_board: the app reopens on the board last used", "[ui][app][shell]")
{
    SECTION("the last board was Interactions")
    {
        App app(true, false);
        app.with_boards(true, QStringLiteral("interactions"));
        app.load();
        CHECK(shell_tab(app) == INTERACTIONS_TAB);
        CHECK(app.shown(QStringLiteral("interactionsStrip")));
        CHECK(app.need(QStringLiteral("shellTabBar"))->property("currentIndex").toInt() == 1);
    }
    SECTION("the last board was Errors, or the second board is off")
    {
        App app(true, false);
        app.with_boards(true, QStringLiteral("errors"));
        app.load();
        CHECK(shell_tab(app) == 0);
        CHECK_FALSE(app.shown(QStringLiteral("interactionsStrip")));
    }
    SECTION("a change of board is remembered")
    {
        App app(true, false);
        app.with_boards(true);
        app.load();
        app.choose_tab_named(QStringLiteral("tabInteractions"));
        CHECK(app.boards->property("lastBoard").toString() == QStringLiteral("interactions"));
        app.choose_tab_named(QStringLiteral("tabReview"));
        // Review is not a board: the last board stays.
        CHECK(app.boards->property("lastBoard").toString() == QStringLiteral("interactions"));
        app.choose_tab_named(QStringLiteral("tabLog"));
        CHECK(app.boards->property("lastBoard").toString() == QStringLiteral("errors"));
    }
}

TEST_CASE("shell.toggle: the switch shows and hides the tab, an empty board offers the setup, nothing is deleted",
          "[ui][app][shell]")
{
    App app(true, false);
    app.with_boards(false);
    app.load();
    const QString mute = app.tile(QStringLiteral("Stopped Responding"));
    app.ui.tap(app.need(mute));
    app.ui.tap(app.need(mute));
    app.ui.settle();
    const int entries = app.count_of(QStringLiteral("Stopped Responding"));
    REQUIRE(entries == 1);

    // On, in Settings: the tab is there at once, and the row says what turning it off does.
    app.choose_tab(SETTINGS_TAB);
    QQuickItem* row = reveal_in_settings(app, QStringLiteral("settingsSecondBoardRow"));
    app.ui.tap(row);
    app.play();
    CHECK(app.boards->property("interactionsEnabled").toBool());
    CHECK(app.shown(QStringLiteral("tabInteractions")));
    CHECK(app.need(QStringLiteral("settingsSecondBoardRow"))->property("checked").toBool());

    // The empty board offers the setup, and the setup is Settings.
    app.choose_tab_named(QStringLiteral("tabInteractions"));
    CHECK(app.shown(QStringLiteral("interactionsEmptyBoard")));
    CHECK(app.shown(QStringLiteral("interactionsStrip")));
    app.tap(QStringLiteral("addInteractionTypes"));
    app.play();
    CHECK(shell_tab(app) == SETTINGS_TAB);

    // Off while on the board: the app goes to Errors. Entries are where they were.
    app.choose_tab_named(QStringLiteral("tabInteractions"));
    app.boards->setProperty("interactionsEnabled", false);
    app.ui.settle();
    app.play();
    CHECK(shell_tab(app) == 0);
    CHECK_FALSE(app.shown(QStringLiteral("tabInteractions")));
    CHECK(app.boards->property("lastBoard").toString() == QStringLiteral("errors"));
    CHECK(app.count_of(QStringLiteral("Stopped Responding")) == entries);

    // On again: the tab is back and the board is as it was.
    app.boards->setProperty("interactionsEnabled", true);
    app.ui.settle();
    app.play();
    CHECK(app.shown(QStringLiteral("tabInteractions")));
    app.choose_tab_named(QStringLiteral("tabInteractions"));
    CHECK(app.shown(QStringLiteral("interactionsEmptyBoard")));
}

TEST_CASE("settings.names: the level of a name in shared logs is a choice, shown only while the second board is on",
          "[ui][app][settings][interactions]")
{
    SECTION("off: no row")
    {
        App app(true, false);
        app.with_boards(false);
        app.load();
        app.choose_tab(SETTINGS_TAB);
        CHECK_FALSE(app.shown(QStringLiteral("settingsNames")));
    }
    SECTION("on: initials to begin with, and the choice is kept")
    {
        App app(true, false);
        app.with_boards(true);
        app.load();
        app.choose_tab(SETTINGS_TAB);
        QQuickItem* row = reveal_in_settings(app, QStringLiteral("settingsNames"));
        CHECK(row->property("value").toString() == QStringLiteral("Initials"));
        app.ui.tap(row);
        app.play();
        CHECK(app.need(QStringLiteral("settingsNamesInitials"))->property("checked").toBool());
        CHECK_FALSE(app.need(QStringLiteral("settingsNamesFull"))->property("checked").toBool());
        app.tap(QStringLiteral("settingsNamesFull"));
        app.play();
        CHECK(app.export_preferences->property("nameExport").toString() == QStringLiteral("full"));
        CHECK(app.need(QStringLiteral("settingsNamesFull"))->property("checked").toBool());
        app.tap(QStringLiteral("settingsNamesHidden"));
        app.play();
        CHECK(app.export_preferences->property("nameExport").toString() == QStringLiteral("hidden"));
        CHECK(app.need(QStringLiteral("settingsNamesHidden"))->property("checked").toBool());
    }
}

TEST_CASE("shell.toggle: turning the board off in Settings leaves Settings where it is and the tab bar of four",
          "[ui][app][shell]")
{
    App app(true, false);
    app.with_boards(true);
    app.load();
    app.choose_tab(SETTINGS_TAB);
    QQuickItem* row = reveal_in_settings(app, QStringLiteral("settingsSecondBoardRow"));
    CHECK(row->property("checked").toBool());
    app.ui.tap(row);
    app.play();
    CHECK_FALSE(app.boards->property("interactionsEnabled").toBool());
    CHECK_FALSE(app.shown(QStringLiteral("tabInteractions")));
    // The Settings tab is still the one shown, though it moved from the fifth place to the fourth.
    CHECK(shell_tab(app) == SETTINGS_TAB);
    CHECK(app.need(QStringLiteral("shellTabBar"))->property("currentIndex").toInt() == 3);
}

TEST_CASE("shell.title_strip_swipe: a swipe from the strip switches boards, a swipe on the board does not",
          "[ui][app][shell]")
{
    App app(true, false);
    app.with_boards(true, QStringLiteral("interactions"));
    app.load();
    QQuickItem* strip = app.need(QStringLiteral("interactionsStrip"));
    QQuickItem* card = app.need(QStringLiteral("interactionsEmptyBoard"));
    REQUIRE(shell_tab(app) == INTERACTIONS_TAB);

    // On the board area, in both directions: nothing happens.
    app.ui.swipe(card, QPointF(card->width() - 20, 60), QPointF(20, 60));
    app.play();
    CHECK(shell_tab(app) == INTERACTIONS_TAB);
    app.ui.swipe(card, QPointF(20, 60), QPointF(card->width() - 20, 60));
    app.play();
    CHECK(shell_tab(app) == INTERACTIONS_TAB);

    // A short drag, and a mostly vertical one, from the strip: nothing.
    app.ui.swipe(strip, QPointF(100, 14), QPointF(120, 14));
    app.play();
    CHECK(shell_tab(app) == INTERACTIONS_TAB);
    app.ui.swipe(strip, QPointF(100, 4), QPointF(160, 40));
    app.play();
    CHECK(shell_tab(app) == INTERACTIONS_TAB);

    // From the strip, along it: Errors.
    app.ui.swipe(strip, QPointF(strip->width() - 20, 14), QPointF(20, 14));
    app.play();
    CHECK(shell_tab(app) == 0);
    CHECK_FALSE(app.shown(QStringLiteral("interactionsStrip")));
    CHECK(app.boards->property("lastBoard").toString() == QStringLiteral("errors"));
}

TEST_CASE("shell.board_area: the Interactions board shares the header, composer and Last bar, and its tiles are 96 pt",
          "[ui][app][shell]")
{
    App app(true, false);
    app.with_boards(true);
    app.load();
    app.ui.layout();
    QQuickItem* composer = app.need(QStringLiteral("logComposer"));
    const QRectF header_errors = app.ui.geometry(app.need(QStringLiteral("logHeaderCard")));
    const QRectF composer_errors = app.ui.geometry(composer);

    app.choose_tab_named(QStringLiteral("tabInteractions"));
    // The same three items, in the same place, and the same draft.
    CHECK(app.ui.geometry(app.need(QStringLiteral("logHeaderCard"))) == header_errors);
    CHECK(app.ui.geometry(app.need(QStringLiteral("logComposer"))) == composer_errors);
    CHECK(app.shown(QStringLiteral("logLastBar")));
    CHECK_FALSE(app.shown(QStringLiteral("logBoard")));
    CHECK(app.need(QStringLiteral("interactionsStripTitle"))->property("text").toString() ==
          QStringLiteral("Observations"));
    CHECK(app.need(QStringLiteral("addInteractionTypes"))->isVisible());

    const QQuickItem* screen = app.need(QStringLiteral("logScreen"));
    const double tile = screen->property("interactionTileHeight").toDouble();
    CHECK(tile == 96.0);
    CHECK(app.ui.geometry(app.need(QStringLiteral("interactionsStrip"))).height() == 28.0);
    // The board area is four rows of 96 pt and the gaps, and ends above the tab bar.
    const QRectF area = app.ui.geometry(app.need(QStringLiteral("interactionBoardLoader")));
    CHECK(area.height() == 4 * 96.0 + 3 * 8.0);
    CHECK(area.bottom() <= app.ui.geometry(app.need(QStringLiteral("shellTabBar"))).top());

    // A shorter window gives the tiles less, and never less than the 88 pt minimum.
    app.ui.set_window_size(QSize(402, 740));
    app.ui.set_safe_area(IPAD_TOP, IPAD_BOTTOM);
    CHECK(screen->property("interactionTileHeight").toDouble() >= 88.0);

    // A draft typed on one board is still there on the other.
    app.services.root().session()->setProperty("draft", QStringLiteral("North Site is quiet"));
    app.choose_tab_named(QStringLiteral("tabLog"));
    CHECK(app.need(QStringLiteral("logComposer"))->property("draft").toString() ==
          QStringLiteral("North Site is quiet"));
}

// ---- Stage 14, I-8: the second board in the larger windows ----

namespace
{
/// A window of the sizes Stage 8 and 13 design for, with the insets of the design frame.
struct SecondBoardWindow
{
    QSize m_Size;
    double m_Top;
    double m_Bottom;
    bool m_Wide;
    const char* m_Name;
};

/// iPads (Regular and Wide) and the foldable frames of Stage 13 (unfolded, book, tabletop, flip tabletop). The fold
/// itself is a posture: until Stage 13 is built the app sees only the size, which is what these cases give it.
const SecondBoardWindow SECOND_BOARD_WINDOWS[] = {
    {QSize(744, 1133), IPAD_TOP, IPAD_BOTTOM, false, "iPad mini portrait"},
    {QSize(820, 1180), IPAD_TOP, IPAD_BOTTOM, false, "iPad Air portrait"},
    {QSize(1032, 1376), IPAD_TOP, IPAD_BOTTOM, false, "iPad Pro 13 portrait"},
    {QSize(1180, 820), IPAD_TOP, IPAD_BOTTOM, true, "iPad Air landscape"},
    {QSize(1133, 744), IPAD_TOP, IPAD_BOTTOM, true, "iPad mini landscape"},
    {QSize(1366, 1024), IPAD_TOP, IPAD_BOTTOM, true, "iPad Pro 13 landscape"},
    {QSize(701, 841), IPAD_TOP, IPAD_BOTTOM, false, "fold open, portrait (Regular until Stage 13)"},
    // The unfolded landscape and book windows (841 x 701) are Wide only with Stage 13 (the app sees them as Regular,
    // where even the Errors board does not fit); the case for them comes with 13.1.
};
} // namespace

TEST_CASE(
    "ipad.second_board_geometry: the tiles are at least 88 pt, the panes and the tab bar are where Stage 8 puts them",
    "[ui][app][ipad][fold]")
{
    App app(true, false);
    app.with_boards(true);
    app.load();
    app.ui.layout();
    QQuickItem* screen = app.need(QStringLiteral("logScreen"));

    for (const SecondBoardWindow& window : SECOND_BOARD_WINDOWS)
    {
        CAPTURE(window.m_Name, window.m_Size.width(), window.m_Size.height());
        const double w = window.m_Size.width();
        // The Errors board first: its tile height is the one the Interactions board must match in these windows.
        app.ui.set_window_size(window.m_Size);
        app.ui.set_safe_area(window.m_Top, window.m_Bottom);
        app.choose_tab_named(QStringLiteral("tabLog"));
        app.ui.layout();
        REQUIRE(app.ui.window_layout()->property("wide").toBool() == window.m_Wide);
        const double errors_tile = screen->property("tileHeight").toDouble();
        const QRectF errors_board = app.ui.geometry(app.need(QStringLiteral("logBoard")));

        app.choose_tab_named(QStringLiteral("tabInteractions"));
        app.ui.layout();
        const double tile = screen->property("interactionTileHeight").toDouble();
        CHECK(tile >= 88.0);
        // Regular, in a tall window: the same tile size as the Errors board (Stage 14, 4.2). Wide: the pane's height
        // less the strip, so a little less, and never under the 88 pt minimum.
        if (window.m_Wide)
        {
            CHECK(tile <= errors_tile);
        }
        else if (window.m_Size.height() >= 1100)
        {
            CHECK(tile == errors_tile);
        }
        else
        {
            // A short window gives the board only the room above the tab bar, and the strip takes some of it.
            CHECK(tile <= errors_tile);
        }
        const QRectF strip = app.ui.geometry(app.need(QStringLiteral("interactionsStrip")));
        const QRectF area = app.ui.geometry(app.need(QStringLiteral("interactionBoardLoader")));
        const QRectF tabs = app.ui.geometry(app.need(QStringLiteral("shellTabBar")));
        // Four rows of tiles and their gaps, under the strip, in the column or pane of the Errors board.
        CHECK(std::abs(area.height() - (4 * tile + 3 * 12.0)) <= 1.0);
        CHECK(std::abs(strip.left() - errors_board.left()) <= 0.5);
        CHECK(std::abs(strip.width() - errors_board.width()) <= 0.5);
        CHECK(strip.height() == 28.0);
        CHECK(area.top() >= strip.bottom());
        CHECK(area.bottom() <= tabs.top() + 0.5);
        CHECK(area.bottom() <= window.m_Size.height() - window.m_Bottom + 0.5);
        CHECK(strip.top() >= window.m_Top - 0.5);
        // The five tabs are in order, inside the window.
        double previous = -1.0;
        for (const QString& name : FIVE_TABS)
        {
            const QRectF rect = app.ui.geometry(app.need(name));
            CHECK(rect.left() >= previous);
            CHECK(rect.right() <= w + 0.5);
            CHECK(rect.width() >= 44.0);
            previous = rect.right() - 0.5;
        }
        if (window.m_Wide)
        {
            // The board in the left pane, the log in the right one; the strip does not run under the log.
            CHECK(strip.right() <= w * 0.7);
            QQuickItem* share = app.need(QStringLiteral("logPaneShare"));
            const QRectF pane = app.ui.geometry(share);
            CHECK(pane.left() >= strip.right());
        }
        else
        {
            // Regular: the 680 pt column, the tab bar in it.
            check_centred(app.ui, app.need(QStringLiteral("interactionsStrip")), w, std::min(LOG_COLUMN, w - 48.0));
            const QRectF first = app.ui.geometry(app.need(QStringLiteral("tabLog")));
            const QRectF last = app.ui.geometry(app.need(QStringLiteral("tabSettings")));
            CHECK(std::abs(last.right() - first.left() - std::min(LOG_COLUMN, w - 48.0)) <= 1.0);
        }
    }
}

TEST_CASE("fold.state_kept: a fold or unfold on the Interactions board loses no draft, focus, board or entry",
          "[ui][app][fold]")
{
    App app(true, false);
    app.with_boards(true);
    app.load();
    app.fill_header();
    log_entries(app, 3);
    const SecondBoardWindow open{QSize(841, 701), IPAD_TOP, IPAD_BOTTOM, true, "open"};
    app.ui.set_window_size(open.m_Size);
    app.ui.set_safe_area(open.m_Top, open.m_Bottom);
    app.choose_tab_named(QStringLiteral("tabInteractions"));
    app.ui.layout();

    app.ui.tap(app.need(QStringLiteral("noteInput")));
    app.ui.type(QStringLiteral("Tester asked about the next step"));
    app.ui.advance(16ms);
    QQuickItem* input = app.ui.focused_input();
    REQUIRE(input != nullptr);
    const int entries = app.services.root().timeline()->rowCount();

    // Open, half folded (the same size, the posture changes), tabletop, the cover screen, and open again.
    for (const QSize size :
         {QSize(841, 701), QSize(701, 841), QSize(344, 882), QSize(466, 678), QSize(701, 841), QSize(841, 701)})
    {
        CAPTURE(size.width(), size.height());
        app.ui.set_window_size(size);
        app.ui.set_safe_area(size.width() > 600 ? IPAD_TOP : 40.0, IPAD_BOTTOM);
        app.ui.layout();
        CHECK(app.services.session().draft() == QStringLiteral("Tester asked about the next step"));
        CHECK(app.ui.focused_input() == input);
        CHECK(app.need(QStringLiteral("logScreen"))->property("onInteractions").toBool());
        CHECK(app.boards->property("lastBoard").toString() == QStringLiteral("interactions"));
        CHECK(app.shown(QStringLiteral("interactionsStrip")));
        CHECK(app.services.root().timeline()->rowCount() == entries);
        CHECK(app.need(QStringLiteral("interactionsStripTitle"))->property("text").toString() ==
              QStringLiteral("Observations"));
    }
}

TEST_CASE("shell.keys: the keys of a computer go through the tabs, the log and back", "[ui][shell][keys]")
{
    App app;
    app.load();
    app.ui.key(Qt::Key_3, Qt::ControlModifier);
    app.play();
    CHECK(app.current_tab() == 2);
    app.ui.key(Qt::Key_N, Qt::ControlModifier);
    app.play();
    CHECK(app.current_tab() == 0);
    QObject* typed = app.ui.window().activeFocusItem();
    REQUIRE(typed != nullptr);
    CHECK(typed->property("inputMethodHints").isValid());

    // Escape ends the typing first, and has nowhere to go from the first page of a tab.
    app.ui.key(Qt::Key_Escape);
    CHECK(app.ui.window().activeFocusItem() != typed);
    app.ui.key(Qt::Key_Escape);
    CHECK(app.current_tab() == 0);

    // A page of Settings goes back to the list.
    app.ui.key(Qt::Key_Comma, Qt::ControlModifier);
    app.play();
    CHECK(app.current_tab() == 3);
    QQuickItem* settings = app.need(QStringLiteral("settingsScreen"));
    REQUIRE(QMetaObject::invokeMethod(settings, "showAbout"));
    app.play();
    REQUIRE(settings->property("depth").toInt() == 2);
    app.ui.key(Qt::Key_Escape);
    app.play();
    CHECK(settings->property("depth").toInt() == 1);
}

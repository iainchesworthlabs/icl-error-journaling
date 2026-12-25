// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "error_journaling/clock.hpp"
#include "error_journaling/configuration.hpp"
#include "error_journaling/ids.hpp"
#include "error_journaling/result.hpp"
#include "error_journaling/time_format.hpp"
#include "error_journaling/time_zone_provider.hpp"
#include "viewmodel/configuration_source.hpp"
#include "viewmodel/environment.hpp"
#include "viewmodel/observer_list.hpp"
#include "viewmodel/storage_gateway.hpp"

#include <QAbstractItemModel>
#include <QObject>
#include <QString>
#include <QStringList>
#include <cstdint>
#include <expected>
#include <functional>
#include <optional>
#include <string>
#include <utility>

namespace ej::viewmodel
{

class BoardLayoutModel;
class ErrorTypeListModel;
class InteractionTypeListModel;
class LocationListModel;
class TemplateListModel;

/// The preferences and the three master lists (PRF-01 to PRF-10), and their import and export. It holds the
/// `Configuration` of Stage 1 as its mirror, saves it through the `ConfigStore` on the storage thread, and is the
/// `ConfigurationSource` the other models read.
///
/// **Saving.** Every change makes a changed copy of the configuration, checks it against the core's rules, and queues
/// one save of the whole file (the JSON the person imports and exports, replaced as a unit). The mirror, the list
/// models and the observers change only when the save has succeeded, so nothing the screen shows is missing from the
/// file. A failed save changes nothing and emits `writeFailed`. One save is in flight at a time: a change that arrives
/// while the last is being saved is refused with a message, so no change is built on one that may still fail.
///
/// **First launch.** Until a valid configuration is in force, `configured` is false and the invokables work on a set-up
/// in progress that is held in memory and shown by the properties and the list models, but is not saved and is not what
/// `configuration()` returns. It is saved, and `configured` becomes true, by the change that gives it a tester and
/// a unit prefix (a configuration without those is not one the importer accepts), or by an import.
///
/// **Effects.** A new tester applies to logs created after it; the open log keeps the one it started with (the log
/// holds its own header). A new unit prefix or time format applies to every log, because neither is stored in a log.
/// Retiring an error type or a location removes it from the pickers and keeps it on past entries.
///
/// The invokables that change something return "" when the change was accepted, or the plain message of the refusal for
/// the screen to show inline. GUI thread only.
class SettingsModel : public QObject, public ConfigurationSource, public ConfigurationEditor
{
    Q_OBJECT
    // True from construction until `load()` has heard from the store, so the first frame does not offer setup to a
    // person who has a saved configuration.
    Q_PROPERTY(bool loading READ loading NOTIFY configurationChanged)
    Q_PROPERTY(bool configured READ configured NOTIFY configurationChanged) // PRF-09: first launch shows setup
    // Empty, or why the saved file was not used at launch ("update the app", a damaged file). The file is kept.
    Q_PROPERTY(QString loadProblem READ load_problem NOTIFY configurationChanged)
    Q_PROPERTY(bool saving READ saving NOTIFY savingChanged)
    Q_PROPERTY(QString tester READ tester NOTIFY configurationChanged)          // PRF-01
    Q_PROPERTY(QString unitPrefix READ unit_prefix NOTIFY configurationChanged) // PRF-02
    // The choices of the environment picker on Today's details, in order, without "None" (PRF-11). Never empty.
    Q_PROPERTY(QStringList unitEnvironments READ unit_environments NOTIFY configurationChanged)
    Q_PROPERTY(QString timeStyle READ time_style NOTIFY timeFormatChanged) // PRF-07: "24h" or "12h"
    Q_PROPERTY(bool timeSeconds READ time_seconds NOTIFY timeFormatChanged)
    Q_PROPERTY(QString timeMeridiem READ time_meridiem NOTIFY timeFormatChanged) // "upper" or "lower"
    // One value that changes whenever the time format does ("12h-seconds-lower"). A QML binding that calls `formatTime`
    // names it, so the binding is evaluated again when the format changes: `text: (settings.timeFormatKey,
    // settings.formatTime(ms, zone))`.
    Q_PROPERTY(QString timeFormatKey READ time_format_key NOTIFY timeFormatChanged)
    Q_PROPERTY(bool includeTotals READ include_totals NOTIFY configurationChanged) // PRF-10
    Q_PROPERTY(QString errorPrefix READ error_prefix NOTIFY configurationChanged)  // PRF-13
    Q_PROPERTY(QAbstractItemModel* errorTypes READ error_types CONSTANT)           // PRF-04
    Q_PROPERTY(QAbstractItemModel* locations READ locations CONSTANT)              // PRF-03
    Q_PROPERTY(QAbstractItemModel* templates READ templates CONSTANT)              // PRF-06
    Q_PROPERTY(QAbstractItemModel* boardLayout READ board_layout CONSTANT)         // PRF-05
    // The board that Settings shows and changes (docs/plan/v1.1.md, item 8): the id of a location, or "" for the board
    // of all locations. `boardLayout` and the positions in `errorTypes` follow it. An id that is not a location in use
    // gives "". It is not saved.
    Q_PROPERTY(QString boardLocation READ board_location WRITE set_board_location NOTIFY boardLocationChanged)
    Q_PROPERTY(QString boardLocationName READ board_location_name NOTIFY boardLocationChanged) // "" for all locations
    // Whether there is a location in use: without one there is nothing to select a board for.
    Q_PROPERTY(bool hasLocations READ has_locations NOTIFY configurationChanged)
    // Whether that location has a board of its own. Without one it shows the common board, and the first change to a
    // tile gives it a copy of its own.
    Q_PROPERTY(bool boardLocationHasOwn READ board_location_has_own NOTIFY boardLocationChanged)
    /// The miniature board of the second board: the same shape as `boardLayout`, over the interaction types in force.
    Q_PROPERTY(QAbstractItemModel* interactionLayout READ interaction_layout CONSTANT)
    // The interaction types of the second board that are not retired (Stage 14, 4.5).
    Q_PROPERTY(QAbstractItemModel* interactionTypes READ interaction_types CONSTANT)
    // The line under the unit prefix field: "Added in front of the number you type each day." (FirstLaunchManual.)
    Q_PROPERTY(QString unitPrefixHint READ unit_prefix_hint CONSTANT)
    // The first board position (1 to 11) with no type on it, or 0 when the board is full: where `addErrorType` puts a
    // new type.
    Q_PROPERTY(int firstEmptyPosition READ first_empty_position NOTIFY boardLocationChanged)
    // The colour slot (1 to 11) the next new error type gets: its colour follows from its place in the master list.
    Q_PROPERTY(int nextColourSlot READ next_colour_slot NOTIFY configurationChanged)

public:
    /// `gateway` and what `environment` refers to (the ids and the zones) must outlive the model. Nothing is read until
    /// `load()`.
    SettingsModel(StorageGateway& gateway, const Environment& environment, QObject* parent = nullptr);
    ~SettingsModel() override;

    /// Reads the saved configuration through the gateway. Once; later calls do nothing. The properties tell the screen
    /// when it has finished (`loading`), and the observers are told if it found a valid configuration.
    void load();

    [[nodiscard]] bool loading() const
    {
        return m_Loading;
    }
    [[nodiscard]] bool saving() const
    {
        return m_Saving;
    }
    [[nodiscard]] QString load_problem() const
    {
        return m_LoadProblem;
    }
    [[nodiscard]] QString tester() const;
    [[nodiscard]] QString unit_prefix() const;
    [[nodiscard]] QStringList unit_environments() const;
    [[nodiscard]] QString time_style() const;
    [[nodiscard]] bool time_seconds() const;
    [[nodiscard]] QString time_meridiem() const;
    [[nodiscard]] QString time_format_key() const;
    [[nodiscard]] bool include_totals() const;
    [[nodiscard]] QString error_prefix() const;
    [[nodiscard]] QAbstractItemModel* error_types() const;
    [[nodiscard]] QAbstractItemModel* locations() const;
    [[nodiscard]] QAbstractItemModel* templates() const;
    [[nodiscard]] QAbstractItemModel* board_layout() const;
    [[nodiscard]] QString board_location() const;
    void set_board_location(const QString& id);
    [[nodiscard]] QString board_location_name() const;
    [[nodiscard]] bool board_location_has_own() const;
    [[nodiscard]] bool has_locations() const;
    [[nodiscard]] QAbstractItemModel* interaction_layout() const;
    [[nodiscard]] QAbstractItemModel* interaction_types() const;
    [[nodiscard]] QString unit_prefix_hint() const;
    [[nodiscard]] int first_empty_position() const;
    [[nodiscard]] int next_colour_slot() const;

    // ConfigurationSource
    [[nodiscard]] bool configured() const override
    {
        return m_Configured;
    }
    [[nodiscard]] const Configuration& configuration() const override
    {
        return m_Configuration;
    }
    void add_observer(ConfigurationObserver& observer) override
    {
        m_Observers.add(observer);
    }
    void remove_observer(ConfigurationObserver& observer) override
    {
        m_Observers.remove(observer);
    }

    // ConfigurationEditor: the Other sheet adds a type to the master list. Needs a configuration in force.
    [[nodiscard]] Result<ErrorTypeId, ConfigEditError> add_error_type(std::string name) override;

    Q_INVOKABLE QString setTester(const QString& name);
    Q_INVOKABLE QString setUnitPrefix(const QString& prefix);
    /// `style` is "24h" or "12h"; `meridiem` is "upper" (AM, PM) or "lower" (am, pm) and only matters for "12h".
    Q_INVOKABLE QString setTimeFormat(const QString& style, bool seconds, const QString& meridiem);
    Q_INVOKABLE QString setIncludeTotals(bool include);
    /// The text before the error name on an error line (PRF-13): at most 12 characters on one line, which may be empty;
    /// spaces at either end are dropped. Returns "" on success, or the refusal in plain words.
    Q_INVOKABLE QString setErrorPrefix(const QString& prefix);
    /// Puts the default, "T|", back.
    Q_INVOKABLE QString resetErrorPrefix();

    /// `from` and `to` are rows of the `locations` model.
    Q_INVOKABLE QString addLocation(const QString& name);
    Q_INVOKABLE QString renameLocation(const QString& id, const QString& name);
    Q_INVOKABLE QString moveLocation(int from, int to);
    /// Retires the location: it leaves the list and the pickers, and past logs still name it.
    Q_INVOKABLE QString removeLocation(const QString& id);

    // The environments of a unit, which Today's details offers (PRF-11). `unitEnvironments` lists them in the order the
    // picker shows them. A name is lower-case letters, digits and dashes, at most 20 characters, not starting or ending
    // with a dash; upper case is lowered; none is listed twice; at least one stays. Each call returns "" on success or
    // the refusal in plain words. `from` and `to` are rows of `unitEnvironments`.
    Q_INVOKABLE QString addUnitEnvironment(const QString& name);
    Q_INVOKABLE QString renameUnitEnvironment(const QString& from, const QString& to);
    Q_INVOKABLE QString moveUnitEnvironment(int from, int to);
    /// A log whose unit has this environment keeps it; the picker stops offering it.
    Q_INVOKABLE QString removeUnitEnvironment(const QString& name);

    /// A new type goes to the end of the master list and onto the first empty board position, in the same change (one
    /// save); when the board is full it is not on the board. `errorTypeAdded` says where it went once it is in force.
    ///
    /// `phrase` is the phrase for the log (docs/plan/v1.1.md, item 3) as the field shows it, with [unit] where the unit
    /// goes; empty writes the name.
    Q_INVOKABLE QString addErrorType(const QString& name, const QString& phrase = {}, const QStringList& details = {});
    /// A new type that goes onto the board at `position` (1 to 11), in one change: the board setup's "New error type".
    /// A type that was on that position goes off the board, as `assignBoardTile` does with a type that was not on it.
    Q_INVOKABLE QString addErrorTypeAt(const QString& name, int position, const QString& phrase = {},
                                       const QStringList& details = {});
    Q_INVOKABLE QString renameErrorType(const QString& id, const QString& name);
    /// The name, the phrase and the details of a type in one change, from its sheet.
    Q_INVOKABLE QString updateErrorType(const QString& id, const QString& name, const QString& phrase,
                                        const QStringList& details);

    /// The id of the error type in use that `text` names, by its id or by its name in any case; empty when there is
    /// none. For a request from outside the app (`bridge::LogRequests`).
    Q_INVOKABLE QString errorTypeFor(const QString& text) const;

    /// The names of the details that a type asks for, in order.
    Q_INVOKABLE QStringList errorDetails(const QString& id) const;
    /// What is wrong with the name at `index`; empty when it can be saved, as a blank one can (it is left out).
    Q_INVOKABLE QString validateErrorDetail(const QStringList& details, int index) const;

    Q_INVOKABLE QString retireErrorType(const QString& id);
    /// The phrase of a type as the field shows it; empty when it has none.
    Q_INVOKABLE QString errorPhrase(const QString& id) const;
    /// What is wrong with a phrase; empty when it can be saved, as an empty one can.
    Q_INVOKABLE QString validateErrorPhrase(const QString& phrase) const;
    /// The line that an error of this type makes in a shared log, for a sample unit at 10:05: "10:05 T| UNIT-27 gave a
    /// wrong response".
    Q_INVOKABLE QString previewErrorLine(const QString& name, const QString& phrase,
                                         const QStringList& details = {}) const;

    // ---- Interaction types (Stage 14, 4.5; the tiles of the second board) ----
    // `line` is what the "Line in the log" field shows: "Paired with [person]", "Began task [answer]", or empty (the
    // line is then the type's name). A type with [person] asks who after it is logged, one with [answer] asks a
    // question, and the others log at once. Each call returns "" on success or the refusal in plain words. A new type
    // goes to the first empty tile of the second board in the same save, or is in Other when the board is full.
    Q_INVOKABLE QString addInteractionType(const QString& name, const QString& line);
    Q_INVOKABLE QString updateInteractionType(const QString& id, const QString& name, const QString& line);
    Q_INVOKABLE QString retireInteractionType(const QString& id);
    /// Positions are 1 to 11, as on the error board.
    Q_INVOKABLE QString moveInteractionTile(int fromPosition, int toPosition);
    /// Puts the type on the tile; a type on the board elsewhere swaps places with the tile's type.
    Q_INVOKABLE QString assignInteractionTile(int position, const QString& interactionTypeId);
    /// Takes the type off the board; it stays in Other.
    Q_INVOKABLE QString removeInteractionTile(const QString& interactionTypeId);
    /// "" for a line that is valid (an empty one is), or the words to show while the person types.
    Q_INVOKABLE QString validateInteractionLine(const QString& line) const;
    /// The line the log would show, with a sample person and answer: "Paired with Alex Sample".
    Q_INVOKABLE QString previewInteractionLine(const QString& name, const QString& line) const;

    /// Positions are the board positions 1 to 11 (the `position` role of `boardLayout`). A drag takes the tile at
    /// `fromPosition` out and puts it at `toPosition`, the tiles between shifting by one.
    Q_INVOKABLE QString moveBoardTile(int fromPosition, int toPosition);
    /// Puts the type on the tile. A type that is on the board elsewhere swaps places with the tile's type; one that is
    /// not takes the tile and sends the tile's type off the board.
    Q_INVOKABLE QString assignBoardTile(int position, const QString& errorTypeId);
    /// Whether the location has a board of its own.
    Q_INVOKABLE bool locationHasBoard(const QString& id) const;
    /// Takes the board of `boardLocation` away, so that the location uses the common one again. The types stay.
    Q_INVOKABLE QString removeLocationBoard();

    Q_INVOKABLE QString addTemplate(const QString& name, const QString& prompt, const QString& pattern);
    Q_INVOKABLE QString renameTemplate(const QString& id, const QString& name);
    Q_INVOKABLE QString updateTemplate(const QString& id, const QString& name, const QString& prompt,
                                       const QString& pattern);
    /// A time of day for the screen, so that QML does no time arithmetic: `utcMs` (milliseconds since 1970 UTC) as the
    /// wall clock of the IANA zone `zone`, in the configured time format ("10:05", "10:05:09 am", "10:05 PM"), by the
    /// core's `format_time`. The zone's rules apply on that date (daylight saving). Empty for a zone that is not known.
    Q_INVOKABLE QString formatTime(qint64 utcMs, const QString& zone) const;
    /// "" for a pattern the renderer accepts, or the message to show while the person types.
    Q_INVOKABLE QString validatePattern(const QString& pattern) const;

    /// The log line a note made from `pattern` and `value` would have, made by the renderer that makes the review
    /// screen's lines: "10:30 Began task 1". The time is `localSeconds` (seconds since local
    /// midnight, 0 to 86399) on today's date in the device zone, in the user's time format; a negative value means
    /// now. A blank `value` is shown as "1", the designs' sample. For a pattern that is not valid it
    /// returns "Fix the line to see an example." (check `validatePattern` to style it differently), and for a
    /// `localSeconds` above 86399 an empty string. Nothing is written.
    Q_INVOKABLE QString previewTemplateLine(const QString& pattern, const QString& value, int localSeconds = -1) const;

    /// What the "Line in the log" field shows for a stored pattern: each {value} is written "[answer]", so nobody has
    /// to type curly brackets. A doubled brace ("{{", "}}", a literal brace in the log) is left as it is. The stored
    /// pattern, and the file format, still say {value}.
    Q_INVOKABLE QString patternToField(const QString& pattern) const;
    /// The stored pattern for what the field shows: each "[answer]" is {value} again. Text the person typed as
    /// {value} stays as it is.
    Q_INVOKABLE QString patternFromField(const QString& field) const;
    /// The question a new template starts with, made from its name: "Began task" gives "Began task?". Empty for a
    /// blank name.
    Q_INVOKABLE QString defaultTemplateQuestion(const QString& name) const;
    /// The line a new template starts with, as the field shows it: "Began task: [answer]". Empty for a blank name.
    Q_INVOKABLE QString defaultTemplateLine(const QString& name) const;

    /// The name of a tile colour slot: "Periwinkle" for 8. Empty for 0 and for a slot above 11. The `colourSlot` of the
    /// error type rows, the board tiles and `TimelineModel::entryForEdit` is the argument.
    Q_INVOKABLE QString colourName(int slot) const;

    /// Reads and checks the file at `path` (at most 1 MiB) on the storage thread; nothing changes. Ends with
    /// `importPrepared` or `importFailed`.
    Q_INVOKABLE void loadImport(const QString& path);
    /// Replaces the configuration with the file `loadImport` prepared, in one save.
    Q_INVOKABLE void applyImport();
    Q_INVOKABLE void discardImport();
    Q_INVOKABLE void exportTo(const QString& path);

signals:
    /// Anything the properties show changed, or `load()` finished.
    void configurationChanged();
    void boardLocationChanged();
    void savingChanged();
    /// The time format differs from what it was: tells a binding on `formatTime` to run again. Not emitted for a change
    /// of anything else.
    void timeFormatChanged();
    /// A file was read and is valid: the counts of what it holds (types and locations not retired, templates), for the
    /// confirmation. Nothing has changed yet.
    void importPrepared(int errorTypes, int locations, int templates);
    /// The file could not be used: the core's plain-English messages, in file order. Nothing changed.
    void importFailed(const QStringList& messages);
    void exportFinished(bool ok, const QString& message);
    /// The same end of an export, in the words of the banner: `title` ("Exported to Files", or "Export failed"),
    /// `fileName` (the last part of the path, "field-test-setup.ejconfig"; empty when nothing was written) and
    /// `message` ("field-test-setup.ejconfig is ready to send.", or the reason). Emitted just before
    /// `exportFinished`, whose `message` is the same text.
    void exportResult(bool ok, const QString& title, const QString& fileName, const QString& message);
    void writeFailed(const QString& operation, const QString& message);
    /// A type added by `addErrorType` or `addErrorTypeAt` is in force (saved, or in the set-up in progress): its name
    /// and the board position it is on, or 0 when the board was full. Not emitted for a type the Other sheet adds.
    void errorTypeAdded(const QString& name, int position);

private:
    using EditResult = std::expected<bool, QString>; // true: changed; false: nothing to do; error: the message
    using Edit = std::function<EditResult(Configuration&)>;

    struct ImportOutcome;

    /// Where `add_type` puts the new type on the board.
    enum class Placement
    {
        OFF_BOARD,   // the Other sheet: the type is for the entry being logged, and the board does not change
        FIRST_EMPTY, // Settings, Error types
        AT_POSITION  // the board setup's picker
    };
    /// What the sheet of an error type sets beside its name, as the file stores it.
    struct ErrorTypeWords
    {
        std::optional<std::string> m_Phrase;
        std::vector<std::string> m_Details;
    };
    struct Added
    {
        ErrorTypeId m_Id;
        int m_Position = 0; // 0: not on the board
    };

    [[nodiscard]] const Configuration& view() const
    {
        return m_Configured ? m_Configuration : m_Setup;
    }

    /// Applies `edit` to a copy of the configuration (or of the set-up) and saves it.
    [[nodiscard]] std::expected<void, ConfigEditError> change(const QString& operation, const Edit& edit,
                                                              bool needs_configured);
    [[nodiscard]] QString change_message(const QString& operation, const Edit& edit);
    [[nodiscard]] std::expected<void, ConfigEditError> commit(Configuration candidate, const QString& operation);
    [[nodiscard]] std::expected<Added, ConfigEditError> add_type(const QString& name, bool needs_configured,
                                                                 Placement placement, int position = 0,
                                                                 ErrorTypeWords words = {});
    [[nodiscard]] static std::expected<ErrorTypeWords, QString> checked_words(const QString& phrase,
                                                                              const QStringList& details);
    /// `addErrorType` and `addErrorTypeAt`: adds, and tells `errorTypeAdded` when the change is in force.
    [[nodiscard]] QString add_and_announce(const QString& name, Placement placement, int position,
                                           const QString& phrase, const QStringList& details);
    /// Today at `local_seconds` after midnight where the device is, for the example of a line; none if there is no such
    /// time.
    [[nodiscard]] std::optional<Timestamp> sample_time(int local_seconds) const;

    void finish_load(Result<std::optional<std::string>, StorageError> result);
    void finish_save(Configuration saved, const QString& operation, const Result<void, StorageError>& result);
    void finish_import(ImportOutcome outcome);
    void publish(bool in_force_changed);
    void set_saving(bool saving);

    StorageGateway& m_Gateway;
    IdGenerator& m_Ids;
    const Clock& m_Clock;
    const DeviceZone& m_Zone;
    const TimeZoneProvider& m_Zones;
    TimeFormat m_ShownTimeFormat; // what the last `publish` showed, to tell whether the format changed

    Configuration m_Configuration; // in force; empty until `m_Configured`
    Configuration m_Setup;         // the first-launch set-up in progress
    bool m_Configured = false;
    bool m_Loading = true;
    bool m_LoadStarted = false;
    bool m_Saving = false;
    QString m_LoadProblem;
    std::optional<Configuration> m_PreparedImport;
    std::uint64_t m_ImportToken = 0;
    // The added type `errorTypeAdded` tells about when the save in flight has finished: its name and position.
    std::optional<std::pair<QString, int>> m_PendingAdded;

    ObserverList<ConfigurationObserver> m_Observers;

    /// The location whose board Settings shows, or none for the common one.
    std::optional<LocationId> m_BoardLocation;

    ErrorTypeListModel* m_ErrorTypes;
    LocationListModel* m_Locations;
    TemplateListModel* m_Templates;
    BoardLayoutModel* m_BoardLayout;
    BoardLayoutModel* m_InteractionLayout;
    InteractionTypeListModel* m_InteractionTypes;
};

} // namespace ej::viewmodel

// SPDX-License-Identifier: GPL-3.0-or-later
// The "Log an error" action, for the Shortcuts app, the Action Button and Siri (docs/plan/v1.1.md, item 4).
//
// The action opens the application and asks it to log an error type. It writes nothing: the application logs the error as it
// does for a tile, so there is one writer of the log. The list of error types is a file that the application writes when its
// setup changes (shortcuts.mm), because the system asks for the list when the application is not on screen.
import AppIntents
import Foundation

struct ErrorTypeEntity: AppEntity, Codable {
    static let typeDisplayRepresentation: TypeDisplayRepresentation = "Error type"
    static let defaultQuery = ErrorTypeQuery()

    let id: String
    let name: String

    var displayRepresentation: DisplayRepresentation {
        DisplayRepresentation(title: "\(name)")
    }

    /// The error types in use, in the order of the list in Settings. Empty until the application has a setup.
    static func all() -> [ErrorTypeEntity] {
        guard let path = ej_shortcut_types_path() else { return [] }
        defer { free(path) }
        guard let data = FileManager.default.contents(atPath: String(cString: path)) else { return [] }
        return (try? JSONDecoder().decode([ErrorTypeEntity].self, from: data)) ?? []
    }
}

struct ErrorTypeQuery: EntityStringQuery {
    func entities(for identifiers: [String]) async throws -> [ErrorTypeEntity] {
        ErrorTypeEntity.all().filter { identifiers.contains($0.id) }
    }

    func entities(matching string: String) async throws -> [ErrorTypeEntity] {
        ErrorTypeEntity.all().filter { $0.name.localizedCaseInsensitiveContains(string) }
    }

    func suggestedEntities() async throws -> [ErrorTypeEntity] {
        ErrorTypeEntity.all()
    }
}

struct LogErrorIntent: AppIntent {
    static let title: LocalizedStringResource = "Log an error"
    static let description = IntentDescription("Opens Field Test and logs an error of the type that you select.")
    static let openAppWhenRun = true

    @Parameter(title: "Error type", requestValueDialog: "Which error type?")
    var errorType: ErrorTypeEntity

    static var parameterSummary: some ParameterSummary {
        Summary("Log \(\.$errorType)")
    }

    @MainActor
    func perform() async throws -> some IntentResult {
        ej_shortcut_log_requested(errorType.id)
        return .result()
    }
}

/// The action is in the Shortcuts app and in the list of the Action Button with no setup.
struct FieldTestShortcuts: AppShortcutsProvider {
    static var appShortcuts: [AppShortcut] {
        AppShortcut(
            intent: LogErrorIntent(),
            phrases: [
                "Log an error in \(.applicationName)",
                "Log \(\.$errorType) in \(.applicationName)",
            ],
            shortTitle: "Log an error",
            systemImageName: "square.and.pencil"
        )
    }
}

/// The application wrote a new list of error types: the system reads it again (shortcuts_hooks.h).
@_cdecl("ej_shortcut_types_changed")
public func shortcutTypesChanged() {
    FieldTestShortcuts.updateAppShortcutParameters()
}

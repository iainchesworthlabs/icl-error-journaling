// SPDX-License-Identifier: GPL-3.0-or-later
// The Lock Screen widget (docs/plan/v1.1.md, item 5): a tap opens the application and logs one error type.
//
// The name of the error type is typed in the settings of the widget. An extension cannot read the application's files without an
// app group, and the application shares no data with anything, so the widget has no list to select from and shows no count.
// The application finds the type by its name and says so when there is none.
import AppIntents
import SwiftUI
import WidgetKit

struct LogErrorConfiguration: WidgetConfigurationIntent {
    static let title: LocalizedStringResource = "Log an error"
    static let description = IntentDescription("Type the name of an error type as it is in Field Test, in Settings.")

    @Parameter(title: "Error type")
    var errorType: String?
}

struct LogErrorEntry: TimelineEntry {
    let date: Date
    let errorType: String

    /// The address that the application reads (libs/ios_bridge, log_requests.hpp). None while no error type is set: a tap then
    /// opens the application and logs nothing.
    var url: URL? {
        guard !errorType.isEmpty else { return nil }
        var parts = URLComponents()
        parts.scheme = "fieldtest"
        parts.host = "log"
        parts.queryItems = [URLQueryItem(name: "type", value: errorType)]
        return parts.url
    }
}

struct LogErrorProvider: AppIntentTimelineProvider {
    func placeholder(in context: Context) -> LogErrorEntry {
        LogErrorEntry(date: .now, errorType: "")
    }

    func snapshot(for configuration: LogErrorConfiguration, in context: Context) async -> LogErrorEntry {
        entry(for: configuration)
    }

    func timeline(for configuration: LogErrorConfiguration, in context: Context) async -> Timeline<LogErrorEntry> {
        Timeline(entries: [entry(for: configuration)], policy: .never)
    }

    private func entry(for configuration: LogErrorConfiguration) -> LogErrorEntry {
        let name = (configuration.errorType ?? "").trimmingCharacters(in: .whitespacesAndNewlines)
        return LogErrorEntry(date: .now, errorType: name)
    }
}

struct LogErrorView: View {
    @Environment(\.widgetFamily) private var family
    let entry: LogErrorEntry

    private var isSet: Bool { !entry.errorType.isEmpty }

    var body: some View {
        content
            .containerBackground(for: .widget) { AccessoryWidgetBackground() }
            .widgetURL(entry.url)
            .accessibilityElement(children: .ignore)
            .accessibilityLabel(isSet ? "Log \(entry.errorType)" : "Field Test. Edit the widget to set an error type.")
    }

    @ViewBuilder private var content: some View {
        switch family {
        case .accessoryInline:
            Label(isSet ? "Log \(entry.errorType)" : "Field Test", systemImage: "square.and.pencil")
        case .accessoryCircular:
            ZStack {
                AccessoryWidgetBackground()
                VStack(spacing: 1) {
                    Image(systemName: "square.and.pencil")
                    Text(isSet ? entry.errorType : "Set up")
                        .font(.caption2)
                        .lineLimit(2)
                        .minimumScaleFactor(0.6)
                        .multilineTextAlignment(.center)
                }
                .padding(4)
            }
        default:
            VStack(alignment: .leading, spacing: 2) {
                Label("Log an error", systemImage: "square.and.pencil")
                    .font(.caption)
                    .widgetAccentable()
                Text(isSet ? entry.errorType : "Edit the widget to set an error type")
                    .font(.headline)
                    .lineLimit(2)
                    .minimumScaleFactor(0.7)
            }
            .frame(maxWidth: .infinity, alignment: .leading)
        }
    }
}

@main
struct LogErrorWidget: Widget {
    var body: some WidgetConfiguration {
        AppIntentConfiguration(kind: "LogError", intent: LogErrorConfiguration.self, provider: LogErrorProvider()) { entry in
            LogErrorView(entry: entry)
        }
        .configurationDisplayName("Log an error")
        .description("A tap opens Field Test and logs the error type that you set.")
        .supportedFamilies([.accessoryRectangular, .accessoryCircular, .accessoryInline])
    }
}

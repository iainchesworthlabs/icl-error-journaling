// SPDX-License-Identifier: GPL-3.0-or-later
pragma ComponentBehavior: Bound
import QtQuick
import ErrorJournalingApp

// The Developer page (docs/profiling.md), from About: the switch that starts Tracy's profiler, what the profiler is doing and the
// addresses to connect to, and the switch that has the next launch wait for Tracy. About lists it in a Debug and a TestFlight
// build, and in the others only after five quick taps on the first heading of the changelog. All of it comes from `developer` (DeveloperModel).
//
// This file is a part of SettingsScreen and is tested through it.
SettingsPage {
    id: root

    required property var developer

    // How often the page asks what the profiler is doing.
    readonly property int refreshMs: 1000

    readonly property bool available: root.developer.profilingAvailable
    readonly property string status: root.developer.profilingStatus
    readonly property string statusText: {
        switch (root.status) {
        case "connected":
            return qsTr("Connected to Tracy.");
        case "listening":
            return qsTr("On. Use Tracy on a computer on the same network, and connect to one of the addresses that follow.");
        case "stopping":
            return qsTr("The profiler stops when you close the app.");
        default:
            return qsTr("Off. When profiling is on, Tracy on a computer on the same network can read how much time the app uses for its work.");
        }
    }

    // The page was left.
    signal closeRequested

    title: qsTr("Developer")
    leadingText: qsTr("About")
    bodySpacing: Theme.space.sectionGap
    onLeadingTriggered: closeRequested()

    // Tracy says nothing when a computer connects, and the device can join a different network.
    Timer {
        interval: root.refreshMs
        repeat: true
        running: root.visible && root.available
        triggeredOnStart: true
        onTriggered: root.developer.refresh()
    }

    GroupedList {
        objectName: "developerProfiling"
        width: parent.width
        visible: root.available
        footer: root.statusText

        SettingsSwitchRow {
            objectName: "developerProfilingSwitch"
            text: qsTr("Profiling")
            checked: root.developer.profilingOn
            onToggled: wanted => root.developer.profilingOn = wanted
        }
    }

    GroupedList {
        objectName: "developerAddresses"
        width: parent.width
        visible: root.available && root.status !== "off"
        title: qsTr("Addresses of this device")
        footer: root.developer.addresses.length === 0 ? qsTr("This device is not on a network.") : ""

        Repeater {
            model: root.developer.addresses

            ListRow {
                required property string modelData

                objectName: "developerAddress"
                text: modelData
                tappable: false
                minimumHeight: Theme.size.rowHeightCompact
            }
        }
    }

    GroupedList {
        objectName: "developerWait"
        width: parent.width
        visible: root.available
        footer: qsTr("The next time the app starts, it waits for Tracy for a maximum of %1 seconds. Tracy can then record the full start. This occurs one time only.").arg(root.developer.launchWaitSeconds)

        SettingsSwitchRow {
            objectName: "developerWaitSwitch"
            text: qsTr("Wait for Tracy")
            checked: root.developer.waitNextLaunch
            onToggled: wanted => root.developer.waitNextLaunch = wanted
        }
    }

    Text {
        objectName: "developerNote"
        x: Theme.space.tileGap / 2
        width: parent.width - 2 * x
        color: Theme.colour.textSecondary
        font: Theme.font.footnote.font
        text: root.available ? qsTr("Tracy reads times and data about this device. It does not read your logs, your notes or the names of people in them. The profiler does not use the internet.") : qsTr("This build has no profiler.")
        textFormat: Text.PlainText
        wrapMode: Text.WordWrap
    }
}

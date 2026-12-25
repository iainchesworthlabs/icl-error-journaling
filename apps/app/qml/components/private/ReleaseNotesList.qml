// SPDX-License-Identifier: GPL-3.0-or-later
pragma ComponentBehavior: Bound
import QtQuick
import ErrorJournalingApp

// The notes of some versions, for the What's New sheet and the changelog page: a heading for each version and a line for each
// change. A screen reader reads the version as a heading and each change as a line of its own; the bullets are drawn and not
// read.
Column {
    id: root

    // The entries of WhatsNewNotes to show, newest first.
    required property var releases
    // Whether taps on the heading of the first version are counted (`firstVersionTapped`).
    property bool countTaps: false

    // The heading of the first version was tapped `count` times in a row. The changelog page uses it; a screen reader is not
    // told of it.
    signal firstVersionTapped(int count)

    spacing: 2 * Theme.space.sectionGap

    Repeater {
        model: root.releases

        delegate: Column {
            id: release

            required property int index
            required property var modelData

            objectName: "releaseNotes"
            width: root.width
            spacing: Theme.space.sectionGap

            Text {
                objectName: "releaseVersion"
                width: parent.width
                wrapMode: Text.WordWrap
                textFormat: Text.PlainText
                color: Theme.colour.textSecondary
                font: Theme.font.bannerTitle.font
                text: qsTr("Version %1").arg(release.modelData.version)
                Accessible.role: Accessible.Heading
                Accessible.name: text

                TapHandler {
                    enabled: root.countTaps && release.index === 0
                    // The heading is one line, so the taps are heard around it too.
                    margin: Math.max(0, (Theme.size.minTouchTarget - parent.height) / 2)
                    onTapped: root.firstVersionTapped(tapCount)
                }
            }

            Repeater {
                model: release.modelData.changes

                delegate: Item {
                    id: change

                    required property string modelData

                    width: release.width
                    height: changeText.height

                    Text {
                        id: bullet

                        textFormat: Text.PlainText
                        color: Theme.colour.primaryText
                        font: Theme.font.body.font
                        text: "•"
                        Accessible.ignored: true
                    }

                    Text {
                        id: changeText

                        objectName: "releaseChange"
                        x: bullet.width + Theme.space.tileGap
                        width: parent.width - x
                        wrapMode: Text.WordWrap
                        textFormat: Text.PlainText
                        color: Theme.colour.textPrimary
                        font: Theme.font.body.font
                        text: Words.forInput(change.modelData)
                        Accessible.role: Accessible.StaticText
                        Accessible.name: text
                    }
                }
            }
        }
    }
}

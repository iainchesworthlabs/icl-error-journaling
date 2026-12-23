// SPDX-License-Identifier: GPL-3.0-or-later
pragma ComponentBehavior: Bound
import QtQuick
import ErrorJournalingApp

// The small sheet that asks for the details of an error (docs/plan/v1.1.md, item 7; EntryDetails.dc.html): Skip and Done in
// the bar, the time of the entry, and a field for each detail that the type asks for. The error is in the log before the
// sheet opens, so Skip, a swipe and a tap outside lose nothing: they leave the entry as it is.
//
// The sheet checks nothing. Done sends the answers to the screen, which asks the session; a refusal comes back as
// `errorText`, under the last field, and the sheet stays open with what was typed. `begin()` opens it empty.
Sheet {
    id: root

    required property string typeName
    // "10:05", as the log shows it.
    property string timeText
    // The names of the details, in order.
    property var names: []
    // What was typed, in the same order.
    property var values: []
    property string errorText

    // Done was selected, or Return was pressed in the last field.
    signal doneRequested(var values)

    function begin(names: var): void {
        root.names = names;
        root.values = names.map(() => "");
        root.errorText = "";
        open();
    }

    function setValue(index: int, text: string): void {
        const next = root.values.slice();
        next[index] = text;
        root.values = next;
        root.errorText = "";
    }

    function focusField(index: int): void {
        const field = fields.itemAt(index) as FormField;
        if (field !== null)
            field.focusField();
    }

    accessibleName: root.typeName
    detent: Sheet.Content
    contentImplicitHeight: bar.height + content.height
    onOpened: root.focusField(0)

    NavBar {
        id: bar

        width: parent.width
        title: root.typeName
        inSheet: true
        leadingText: qsTr("Skip")
        trailingText: qsTr("Done")
        onLeadingTriggered: root.close()
        onTrailingTriggered: root.doneRequested(root.values)
    }

    // The sheet is as tall as its content until the keyboard and large text leave less room; then it scrolls.
    Flickable {
        id: flick

        // The field with the focus is kept in view, also when the keyboard comes up under it.
        property Item focused: null

        onFocusedChanged: showFocused()
        onHeightChanged: showFocused()

        function showFocused(): void {
            const field = focused;
            if (field === null)
                return;
            const bottom = field.y + field.height;
            if (field.y < contentY)
                contentY = field.y;
            else if (bottom > contentY + height)
                contentY = Math.min(bottom - height, field.y);
        }

        y: bar.height
        width: parent.width
        height: Math.max(0, parent.height - y)
        clip: true
        contentWidth: width
        contentHeight: content.height
        boundsBehavior: Flickable.StopAtBounds

        Column {
            id: content

            objectName: "errorDetailsContent"
            x: Theme.space.screenMargin
            width: flick.width - 2 * Theme.space.screenMargin
            spacing: Theme.space.screenMargin
            bottomPadding: Theme.space.screenMargin

            Item {
                width: parent.width
                height: Math.max(tick.height, logged.height)
                Accessible.role: Accessible.StaticText
                Accessible.name: logged.text

                Icon {
                    id: tick

                    y: (logged.height - height) / 2
                    size: Theme.size.badge * 3 / 4
                    kind: "check"
                    colour: Theme.colour.primaryText
                }

                Text {
                    id: logged

                    objectName: "errorDetailsLogged"
                    x: tick.width + Theme.space.tileGap
                    width: parent.width - x
                    color: Theme.colour.textPrimary
                    font: Theme.font.messageText.font
                    text: qsTr("Logged at %1. Add the details, or skip.").arg(root.timeText)
                    textFormat: Text.PlainText
                    wrapMode: Text.WordWrap
                    Accessible.ignored: true
                }
            }

            Repeater {
                id: fields

                model: root.names

                delegate: FormField {
                    required property int index
                    required property string modelData
                    readonly property bool last: index === root.names.length - 1

                    objectName: "errorDetailField"
                    width: content.width
                    compact: true
                    surface: Theme.colour.surfaceRaised
                    label: modelData
                    text: root.values[index] ?? ""
                    errorText: last ? root.errorText : ""
                    onHasFocusChanged: {
                        if (hasFocus)
                            flick.focused = this;
                    }
                    onTextEdited: text => root.setValue(index, text)
                    onAccepted: {
                        if (last)
                            root.doneRequested(root.values);
                        else
                            root.focusField(index + 1);
                    }
                }
            }
        }
    }
}

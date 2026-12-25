// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import ErrorJournalingApp

// A date in three columns: the day, the month and the year. It looks and moves as TimeTumbler does, and shares its column.
//
// `date` is ISO text ("2026-11-07") that the screen sets, and `dateEdited(date)` is emitted once for each change the user makes.
// The tumbler never assigns `date`, so a binding on it is never broken. The days are those of the month that is shown: from
// 31 October, a turn of the month to November shows the 30th. The years are `firstYear` to `lastYear`. A date that the screen
// does not accept is the screen's to refuse.
Item {
    id: root

    required property string date
    required property int firstYear
    required property int lastYear
    property string accessibleName: qsTr("Date")
    property string dayLabel: qsTr("Day")
    property string monthLabel: qsTr("Month")
    property string yearLabel: qsTr("Year")
    property var monthNames: [qsTr("Jan"), qsTr("Feb"), qsTr("Mar"), qsTr("Apr"), qsTr("May"), qsTr("Jun"), qsTr("Jul"), qsTr("Aug"), qsTr("Sep"), qsTr("Oct"), qsTr("Nov"), qsTr("Dec")]
    property color surface: Theme.colour.surfaceRaised

    // The date the columns show.
    property string shownDate

    signal dateEdited(string date)

    property bool syncing: false

    // As in TimeTumbler: rows of 44 pt at least, five of them, the middle one selected.
    readonly property real rowHeight: Math.max(Theme.size.minTouchTarget, Theme.font.headerUnit.size * 1.5)
    readonly property int visibleCount: 5
    // Wide enough for a year in the largest text, where the three columns have the space.
    readonly property real columnWidth: Math.min(Math.max(Theme.size.minTouchTarget * 2, Theme.font.tumblerSelected.size * 3), (width - 2 * Theme.space.tileGap - 2 * columns.spacing) / 3)

    implicitWidth: Theme.frame.width - 2 * Theme.space.screenMargin
    implicitHeight: card.height
    width: parent ? parent.width : implicitWidth

    Accessible.role: Accessible.Grouping
    Accessible.name: root.accessibleName

    function daysIn(year: int, month: int): int {
        return new Date(Date.UTC(year, month, 0)).getUTCDate();
    }

    function numbers(from: int, to: int): var {
        const labels = [];
        for (let i = from; i <= to; ++i)
            labels.push(String(i));
        return labels;
    }

    function isoText(year: int, month: int, day: int): string {
        return "%1-%2-%3".arg(String(year).padStart(4, "0")).arg(String(month).padStart(2, "0")).arg(String(day).padStart(2, "0"));
    }

    // Moves the columns to a date, without emitting.
    function show(iso: string): void {
        const parts = iso.split("-").map(Number);
        if (parts.length !== 3)
            return;
        root.syncing = true;
        const days = root.daysIn(parts[0], parts[1]);
        if (dayColumn.model === undefined || dayColumn.model.length !== days)
            dayColumn.model = root.numbers(1, days);
        dayColumn.jumpTo(parts[2] - 1);
        monthColumn.jumpTo(parts[1] - 1);
        yearColumn.jumpTo(parts[0] - root.firstYear);
        root.shownDate = iso;
        root.syncing = false;
    }

    // A column moved: the date the columns show now.
    function columnsMoved(): void {
        if (root.syncing || dayColumn.model === undefined)
            return;
        const year = root.firstYear + yearColumn.currentIndex;
        const month = monthColumn.currentIndex + 1;
        const days = root.daysIn(year, month);
        const iso = root.isoText(year, month, Math.min(dayColumn.currentIndex + 1, days));
        if (iso === root.shownDate)
            return;
        if (dayColumn.model.length !== days) {
            root.syncing = true;
            dayColumn.model = root.numbers(1, days);
            dayColumn.jumpTo(Number(iso.slice(8)) - 1);
            root.syncing = false;
        }
        root.shownDate = iso;
        root.dateEdited(iso);
    }

    function rebuild(): void {
        root.syncing = true;
        monthColumn.model = root.monthNames;
        yearColumn.model = root.numbers(root.firstYear, root.lastYear);
        root.syncing = false;
        root.show(root.date);
    }

    onDateChanged: {
        if (root.date !== root.shownDate)
            root.show(root.date);
    }
    onFirstYearChanged: root.rebuild()
    onLastYearChanged: root.rebuild()
    Component.onCompleted: root.rebuild()

    Rectangle {
        id: card

        objectName: "dateTumblerCard"
        width: parent.width
        height: columns.height + Theme.space.sectionGap + Theme.space.tileGap
        radius: Theme.radius.groupedList
        color: root.surface

        // The selection band behind the middle row, placed as TimeTumbler places its own.
        Rectangle {
            x: Theme.space.tileGap
            y: Theme.space.sectionGap + dayColumn.headingHeight + root.rowHeight * Math.floor(root.visibleCount / 2) + Theme.border.otherWidth * 2
            width: parent.width - 2 * Theme.space.tileGap
            height: root.rowHeight
            radius: Theme.radius.small
            color: Theme.colour.timeChipBackground
        }

        Row {
            id: columns

            y: Theme.space.sectionGap
            anchors.horizontalCenter: parent.horizontalCenter
            spacing: Theme.space.sectionGap

            TumblerColumn {
                id: dayColumn

                heading: root.dayLabel
                rowHeight: root.rowHeight
                visibleCount: root.visibleCount
                columnWidth: root.columnWidth
                onMoved: root.columnsMoved()
            }
            TumblerColumn {
                id: monthColumn

                heading: root.monthLabel
                rowHeight: root.rowHeight
                visibleCount: root.visibleCount
                columnWidth: root.columnWidth
                onMoved: root.columnsMoved()
            }
            TumblerColumn {
                id: yearColumn

                heading: root.yearLabel
                wrap: false
                rowHeight: root.rowHeight
                visibleCount: root.visibleCount
                columnWidth: root.columnWidth
                onMoved: root.columnsMoved()
            }
        }
    }
}

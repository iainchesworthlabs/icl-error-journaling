#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
"""Write the mock-ups of version 1.1 (docs/design/screens/<Name>.dc.html and <Name>.dark.dc.html).

    python tools/visual/v1_1_mockups.py [--check]

The screens of items 2, 3, 7 and 8 of docs/plan/v1.1.md, for the owner's review before any QML is written:

    HistoryTools        History with the rows for the counts and the CSV export
    ErrorCounts         the number of errors of each type over some days
    ExportCsv           the range of dates and what the file holds
    ErrorTypeDetails    an error type with a phrase and two details to ask for
    EntryDetails        the sheet that asks for the details after a tile is logged
    ReviewDetails       the log with a phrase and with details
    BoardLocations      the sheet that selects which board to set up
    BoardForLocation    Settings with a board of its own for one location

They are static HTML at the phone's frame (402 x 874 pt) and reuse the building blocks of tools/visual/help_mockups.py. Every
colour comes from docs/design/tokens.json. With --check it writes nothing and fails when a file is not what it would write.
"""

from __future__ import annotations

import argparse
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))

import ipad_mockups as base
from help_mockups import MARGIN, PHONE, SAFE_TOP, Phone, large_title, nav, rows, stack, sub_line, tab_bar
from ipad_mockups import dimmed, icon

ROOT = base.ROOT
SCREENS = base.SCREENS
KEYBOARD = 291


# ---- pieces ----


def caption(p: Phone, text: str) -> str:
    return f'<div style="font-size: 13px; line-height: 1.4; color: {p.c["textSecondary"]}; margin: -4px 4px 0">{text}</div>'


def field(p: Phone, text: str, placeholder: bool = False, focused: bool = False) -> str:
    c = p.c
    border = f'2px solid {c["primaryText"]}' if focused else f'1px solid {c["border"]}'
    ink = c["textPlaceholder"] if placeholder else c["textPrimary"]
    return (
        f'<div style="background: {c["surfaceRaised"]}; border: {border}; border-radius: 12px; box-sizing: border-box; min-height: 48px; '
        f'display: flex; align-items: center; padding: 0 14px; font-size: 17px; color: {ink}">{text}</div>'
    )


def example(p: Phone, text: str) -> str:
    return (
        f'<div style="background: {p.c["surfaceRaised"]}; border-radius: 12px; padding: 12px 14px; font-size: 14px; line-height: 1.45">'
        f"{text}</div>"
    )


def token(p: Phone, text: str) -> str:
    """A placeholder in a field, drawn as a chip so that nobody has to type braces."""
    c = p.c
    return (
        f'<span style="background: {c["primaryTint"]}; color: {c["primaryText"]}; border-radius: 6px; padding: 2px 6px; margin-right: 5px; '
        f'font-weight: 600">{text}</span>'
    )


def sheet(p: Phone, top: int, left: str, title: str, right: str, inner: str, bottom: int = 0) -> str:
    c = p.c
    return (
        f'<div role="dialog" aria-label="{title}" style="position: absolute; left: 0; right: 0; top: {top}px; bottom: {bottom}px; '
        f'background: {c["sheetBackground"]}; border-radius: 16px 16px 0 0; box-shadow: 0 -4px 24px rgba(0,0,0,0.25)">'
        f'<div style="width: 36px; height: 5px; border-radius: 3px; background: {c["border"]}; margin: 8px auto 0"></div>'
        f'<div style="display: flex; align-items: center; height: 44px; padding: 8px 16px; font-size: 17px; color: {c["primaryText"]}">'
        f'<span style="min-width: 64px">{left}</span>'
        f'<h1 style="flex: 1 1 0; margin: 0; text-align: center; font-size: 17px; font-weight: 600; color: {c["textPrimary"]}">{title}</h1>'
        f'<span style="min-width: 64px; text-align: right; font-weight: 600">{right}</span></div>'
        f'<div style="padding: 4px 16px 0; display: flex; flex-direction: column; gap: 12px">{inner}</div></div>'
    )


def keyboard(p: Phone) -> str:
    c = p.c
    return (
        f'<div aria-hidden="true" style="position: absolute; left: 0; right: 0; bottom: 0; height: {KEYBOARD}px; '
        f'background: {c["searchBackground"]}; border-top: 1px solid {c["border"]}; box-sizing: border-box; display: flex; '
        f'align-items: center; justify-content: center; color: {c["textSecondary"]}; font-size: 13px">System keyboard</div>'
    )


def segments(p: Phone, labels: list[str], selected: int) -> str:
    c = p.c
    items = "".join(
        f'<div role="radio" aria-checked="{"true" if i == selected else "false"}" style="flex: 1 1 0; height: 40px; border-radius: 9px; '
        f'display: flex; align-items: center; justify-content: center; gap: 6px; font-size: 15px; '
        + (
            f'font-weight: 600; background: {c["surfaceRaised"]}; color: {c["primaryText"]}">{icon("tick", c["primaryText"], 14, 2.5)}'
            if i == selected
            else f'font-weight: 500; color: {c["textPrimary"]}">'
        )
        + f"{label}</div>"
        for i, label in enumerate(labels)
    )
    return f'<div role="radiogroup" style="display: flex; gap: 2px; padding: 2px; border-radius: 11px; background: {c["searchBackground"]}">{items}</div>'


def small_board(p: Phone, order: list[int]) -> str:
    """The miniature board of Settings; `order` gives the type of each of the 11 positions."""
    c = p.c
    shared = "height: 58px; border-radius: 12px; padding: 8px; box-sizing: border-box; display: flex; align-items: flex-end; font-size: 11.5px; font-weight: 600; line-height: 1.2"
    tiles = "".join(f'<div style="{shared}; background: {p.tiles[i]}">{base.TYPES[i][0]}</div>' for i in order)
    other = f'<div style="{shared}; border: 1.5px dashed {p.other_border}; background: {p.other_fill}; color: {c["textSecondary"]}">Other… (fixed)</div>'
    return f'<div style="display: grid; grid-template-columns: repeat(3, minmax(0, 1fr)); gap: 6px">{tiles}{other}</div>'


# ---- item 2: History ----


def past_logs(p: Phone) -> str:
    c = p.c

    def log(place: str, detail: str, shared: str, last: bool) -> str:
        border = "" if last else f"border-bottom: 1px solid {c['divider']}; "
        return (
            f'<div style="display: flex; align-items: center; gap: 10px; height: 60px; padding: 0 14px; {border}">'
            f'<div style="flex-grow: 1"><div style="font-size: 16px; font-weight: 600">{place}</div>'
            f'<div style="font-size: 13px; color: {c["textSecondary"]}; margin-top: 2px">{detail}</div></div>'
            f'{icon("tick", c["primaryText"], 16, 2.5)}<span style="font-size: 13px; color: {c["textSecondary"]}">{shared}</span>'
            f'{icon("chevron", c["textSecondary"], 14)}</div>'
        )

    def day(date: str, logs: str) -> str:
        return p.section_label(date) + f'<div style="background: {c["surface"]}; border-radius: 14px; overflow: hidden">{logs}</div>'

    return day(
        "6 Nov 2026",
        log("UNIT-27 · South Site", "4 entries · v1.4.2", "Shared 17:42", False)
        + log("UNIT-27 · North Site", "9 entries · v1.4.1", "Shared 12:15", True),
    ) + day("5 Nov 2026", log("UNIT-27 · North Site", "12 entries · v1.4.1", "Shared 16:58", True))


def history_tools(p: Phone) -> str:
    return (
        large_title(p, "History", SAFE_TOP)
        + sub_line(p, "Past logs, newest first. Today’s log is on the Review tab.", SAFE_TOP + 46)
        + stack(
            SAFE_TOP + 100,
            rows(p, [("Error counts", "", "chevron"), ("Export as CSV", "", "chevron")]) + past_logs(p),
        )
        + tab_bar(p, 2)
    )


def error_counts(p: Phone) -> str:
    c = p.c
    counts = [(0, 9), (7, 6), (8, 4), (2, 3), (3, 1), (9, 1)]
    items = []
    for i, (kind, count) in enumerate(counts):
        border = "" if i == len(counts) - 1 else f"border-bottom: 1px solid {c['divider']}; "
        items.append(
            f'<div style="display: flex; align-items: center; gap: 10px; height: 48px; padding: 0 14px; {border}font-size: 16px">'
            f'<span style="width: 18px; height: 18px; border-radius: 4px; border: 1px solid {c["border"]}; box-sizing: border-box; '
            f'background: {p.tiles[kind]}"></span><span style="flex-grow: 1">{base.TYPES[kind][0]}</span>'
            f'<span style="font-weight: 600; font-variant-numeric: tabular-nums">{count}</span></div>'
        )
    return (
        nav(p, "History")
        + large_title(p, "Error counts", SAFE_TOP + 52)
        + stack(
            SAFE_TOP + 104,
            segments(p, ["7 days", "30 days", "All"], 0)
            + f'<div style="margin: 8px 4px 0"><div style="font-size: 22px; font-weight: 700">{sum(n for _, n in counts)} errors</div>'
            f'<div style="font-size: 15px; color: {c["textSecondary"]}; margin-top: 2px">1 to 7 Nov 2026, with today’s log</div></div>'
            + f'<div style="background: {c["surface"]}; border-radius: 14px; overflow: hidden">{"".join(items)}</div>'
            + caption(p, "Notes, observations and deleted entries are not counted. A type with no errors on these days is not in the list."),
        )
        + tab_bar(p, 2)
    )


def export_csv(p: Phone) -> str:
    return (
        nav(p, "History")
        + large_title(p, "Export as CSV", SAFE_TOP + 52)
        + stack(
            SAFE_TOP + 104,
            segments(p, ["7 days", "30 days", "All"], 1)
            + rows(p, [("From", "9 Oct 2026", "chevron"), ("To", "7 Nov 2026", "chevron")])
            + caption(p, "9 logs, 74 entries. Today’s log is in the file.")
            + f'<div style="height: 4px"></div>{p.section_label("In the file")}'
            + rows(p, [("Names of people", "Initials", "chevron")])
            + caption(
                p,
                "There is one row for each entry. It has the date, the time, the kind of entry, its type, the text of the line, the note, the unit, the location and "
                "the software version. A spreadsheet can open the file.",
            )
            + f'<div style="height: 8px"></div>{p.primary_button("Share CSV file", "share")}',
        )
        + tab_bar(p, 2)
    )


# ---- items 3 and 7: error types ----


def error_type_details(p: Phone) -> str:
    c = p.c
    small = (
        f'<span style="align-self: flex-start; height: 32px; padding: 0 12px; border-radius: 16px; border: 1px solid {c["border"]}; '
        f'background: {c["surfaceRaised"]}; color: {c["primaryText"]}; font-size: 13px; font-weight: 600; display: flex; align-items: center; gap: 6px">'
        f'{icon("plus", c["primaryText"], 14)}Insert unit</span>'
    )
    colour = (
        f'<div style="background: {c["surfaceRaised"]}; border-radius: 14px; display: flex; align-items: center; gap: 10px; min-height: 48px; '
        f'padding: 0 14px; font-size: 16px"><span style="width: 18px; height: 18px; border-radius: 4px; border: 1px solid {c["border"]}; '
        f'box-sizing: border-box; background: {p.tiles[0]}"></span>Sky</div>'
    )
    retire = (
        f'<div style="height: 54px; border-radius: 14px; background: {c["surfaceRaised"]}; color: {c["destructive"]}; display: flex; '
        f'align-items: center; justify-content: center; font-size: 17px; font-weight: 600">Retire this error type</div>'
    )
    behind = large_title(p, "Error types", SAFE_TOP + 52)
    return dimmed(behind) + sheet(
        p,
        SAFE_TOP,
        "Cancel",
        "Error type",
        "Save",
        p.section_label("Name")
        + field(p, "Wrong Response")
        + p.section_label("Phrase in the log (optional)")
        + field(p, token(p, "unit") + "gave a wrong response")
        + small
        + p.section_label("Details to ask for (optional)")
        + field(p, "Expected")
        + field(p, "Actual")
        + caption(p, "The app logs the error first, then asks for these.")
        + p.section_label("Example")
        + example(p, "10:05 T| UNIT-27 gave a wrong response (Expected: task 2, Actual: task 3)")
        + p.section_label("Colour")
        + colour
        + retire,
    )


def entry_details(p: Phone) -> str:
    base.TILE_GAP = 8
    base.TILE_LABEL = 13.5
    behind = stack(SAFE_TOP, p.header_card() + p.composer() + p.last_bar() + p.board(PHONE.width - 2 * MARGIN, 104)) + tab_bar(p, 0)
    return (
        dimmed(behind)
        + sheet(
            p,
            238,
            "Skip",
            "Wrong Response",
            "Done",
            f'<div style="display: flex; align-items: center; gap: 8px; font-size: 15px">{icon("tick", p.c["primaryText"], 18, 2.5)}'
            f"Logged at 10:05. Add the details, or skip.</div>"
            + p.section_label("Expected")
            + field(p, "task 2")
            + p.section_label("Actual")
            + field(p, "task 3", focused=True),
            KEYBOARD,
        )
        + keyboard(p)
    )


def review_details(p: Phone) -> str:
    c = p.c
    entries = [
        ("09:42", "T|", "Timed Out"),
        ("10:05", "T|", "UNIT-27 gave a wrong response (Expected: task 2, Actual: task 3)"),
        ("10:20", "T|", "Stopped Responding"),
        ("10:30", "", "Began task 1"),
        ("11:02", "T|", "UNIT-27 gave a wrong response (Expected: task 1) – second try"),
        ("11:40", "T|", "UNIT-27 gave a wrong response"),
    ]
    border = f"border: 1px solid {c['reviewDivider']}; " if p.dark else ""
    lines = "".join(
        f'<div style="display: flex; gap: 12px; padding: 12px 14px; font-size: 15px; line-height: 1.35'
        + ("" if i == len(entries) - 1 else f'; border-bottom: 1px solid {c["reviewDivider"]}')
        + f'"><span style="font-variant-numeric: tabular-nums; color: {c["reviewTextSecondary"]}; min-width: 44px">{time}</span>'
        f'<span><span style="color: {c["reviewTextSecondary"]}">{marker}</span> {text}</span></div>'
        for i, (time, marker, text) in enumerate(entries)
    )
    return (
        large_title(p, "Today’s log", SAFE_TOP + 40)
        + f'<div style="position: absolute; left: {MARGIN}px; top: {SAFE_TOP + 10}px; font-size: 15px; color: {c["textSecondary"]}">Sat 7 Nov · 6 entries</div>'
        + stack(
            SAFE_TOP + 92,
            p.header_block()
            + f'<div style="background: {c["reviewSurface"]}; {border}border-radius: 14px; overflow: hidden">{lines}</div>'
            + p.primary_button("Share log", "share"),
        )
        + tab_bar(p, 1)
    )


# ---- item 8: a board for each location ----


def board_for(p: Phone, value: str) -> str:
    return rows(p, [("Board for", value, "chevron")])


def settings_board(p: Phone, value: str, order: list[int], after: str) -> str:
    return (
        large_title(p, "Settings", SAFE_TOP)
        + stack(
            SAFE_TOP + 54,
            p.section_label("Your board") + board_for(p, value) + small_board(p, order) + after,
        )
        + tab_bar(p, 3)
    )


HINT = "Hold and drag a tile to move it. Tap a tile to change its error type, or + to add one. Each type keeps its colour."
MORE = [("Error types", "", "chevron"), ("Note templates", "", "chevron"), ("Locations", "", "chevron")]


def board_locations(p: Phone) -> str:
    c = p.c
    choices = [
        ("All locations", "Used where a location has no board of its own", False),
        ("North Site", "Has its own board. You are here today", True),
        ("South Site", "Uses the board for all locations", False),
    ]
    items = []
    for i, (name, detail, selected) in enumerate(choices):
        border = "" if i == len(choices) - 1 else f"border-bottom: 1px solid {c['divider']}; "
        items.append(
            f'<div role="radio" aria-checked="{"true" if selected else "false"}" style="display: flex; align-items: center; gap: 10px; '
            f'min-height: 60px; padding: 0 14px; {border}"><div style="flex-grow: 1"><div style="font-size: 16px; '
            f'font-weight: {600 if selected else 400}">{name}</div><div style="font-size: 13px; color: {c["textSecondary"]}; margin-top: 2px">{detail}</div></div>'
            f'{icon("tick", c["primaryText"], 20, 2.5) if selected else ""}</div>'
        )
    behind = settings_board(p, "North Site", [7, 8, 0, 9, 5, 6, 1, 2, 3, 4, 10], rows(p, MORE))
    return dimmed(behind) + sheet(
        p,
        PHONE.height - 400,
        "",
        "Board for",
        "Done",
        f'<div style="background: {c["surfaceRaised"]}; border-radius: 14px; overflow: hidden">{"".join(items)}</div>'
        + caption(p, "The Log screen shows the board of the location in Today’s details. The error types are the same everywhere, so counts do not change."),
    )


def board_for_location(p: Phone) -> str:
    c = p.c
    remove = (
        f'<div style="background: {c["surface"]}; border-radius: 14px; height: 48px; padding: 0 14px; display: flex; align-items: center; '
        f'font-size: 16px; color: {c["primaryText"]}">Use the board for all locations here</div>'
    )
    return settings_board(
        p,
        "North Site",
        [7, 8, 0, 9, 5, 6, 1, 2, 3, 4, 10],
        caption(p, HINT) + remove + caption(p, "This removes the North Site layout. The error types stay.") + rows(p, MORE),
    )


# name -> (title, builder)
SCREENS_TO_WRITE = {
    "HistoryTools": ("History, counts and CSV export", history_tools),
    "ErrorCounts": ("Error counts", error_counts),
    "ExportCsv": ("Export as CSV", export_csv),
    "ErrorTypeDetails": ("Error type, phrase and details", error_type_details),
    "EntryDetails": ("Details of a logged error", entry_details),
    "ReviewDetails": ("Today’s log, phrases and details", review_details),
    "BoardLocations": ("Which board to set up", board_locations),
    "BoardForLocation": ("Settings, a board for one location", board_for_location),
}
SHEETS = ("ErrorTypeDetails", "EntryDetails", "BoardLocations")


def outputs() -> dict[Path, str]:
    files = {}
    for name, (title, make) in SCREENS_TO_WRITE.items():
        for dark in (False, True):
            page = Phone(dark)
            background = page.c["sheetScrim"] if name in SHEETS else page.c["reviewBackground"] if name == "ReviewDetails" else None
            text = page.document(title, make(page), background)
            files[SCREENS / f"{name}{page.suffix()}.dc.html"] = text.replace("help_mockups.py", Path(__file__).name)
    return files


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--check", action="store_true", help="write nothing; fail when a file is not what would be written")
    args = parser.parse_args(argv)
    stale = []
    for path, text in outputs().items():
        if path.is_file() and path.read_text(encoding="utf-8") == text:
            continue
        if args.check:
            stale.append(path.name)
        else:
            path.write_text(text, encoding="utf-8", newline="\n")
            print(f"wrote {path.relative_to(ROOT)}")
    if stale:
        print(f"not current (run tools/visual/{Path(__file__).name}): " + ", ".join(stale), file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())

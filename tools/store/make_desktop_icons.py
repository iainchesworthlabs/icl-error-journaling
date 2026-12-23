#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
"""Make the Windows and Linux icons from the drawing in tools/store/make_app_icon.py.

    python3 tools/store/make_desktop_icons.py [--out apps/app/packaging]

Writes windows/field-test.ico (the program, its installer and its shortcut) and linux/icons/<size>.png (the icon theme).
A phone cuts the corners of an icon itself and a desktop does not, so the corners are rounded here, on a transparent
background. The output depends only on the drawing and on the Pillow version (requirements/store.txt).
"""

from __future__ import annotations

import argparse
import sys
from pathlib import Path

from PIL import Image, ImageDraw

import make_app_icon

ROOT = Path(__file__).resolve().parents[2]
DEFAULT_OUT = ROOT / "apps" / "app" / "packaging"

ICO_SIZES = (16, 20, 24, 32, 40, 48, 64, 256)
LINUX_SIZES = (48, 64, 128, 256, 512)
CORNER = 0.2  # the radius of a corner, as a part of the side
SUPERSAMPLE = 4


def draw_rounded() -> Image.Image:
    """The icon at its full size with rounded, transparent corners."""
    icon = make_app_icon.draw_icon().convert("RGBA")
    side = icon.width
    mask = Image.new("L", (side * SUPERSAMPLE, side * SUPERSAMPLE), 0)
    ImageDraw.Draw(mask).rounded_rectangle(
        [0, 0, side * SUPERSAMPLE - 1, side * SUPERSAMPLE - 1], radius=int(side * SUPERSAMPLE * CORNER), fill=255
    )
    icon.putalpha(mask.resize((side, side), Image.Resampling.LANCZOS))
    return icon


def make_all(out: Path = DEFAULT_OUT) -> dict[str, Path]:
    icon = draw_rounded()
    scaled = {
        size: icon.resize((size, size), Image.Resampling.LANCZOS) for size in sorted({*ICO_SIZES, *LINUX_SIZES})
    }
    paths = {"windows": out / "windows" / "field-test.ico"}
    paths["windows"].parent.mkdir(parents=True, exist_ok=True)
    # Every size is given, so that Pillow scales nothing itself.
    largest = scaled[ICO_SIZES[-1]]
    largest.save(
        paths["windows"],
        format="ICO",
        sizes=[(size, size) for size in ICO_SIZES],
        append_images=[scaled[size] for size in ICO_SIZES[:-1]],
    )
    for size in LINUX_SIZES:
        path = out / "linux" / "icons" / f"{size}.png"
        path.parent.mkdir(parents=True, exist_ok=True)
        scaled[size].save(path, format="PNG")
        paths[f"linux {size}"] = path
    return paths


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description=__doc__.split("\n", 1)[0])
    parser.add_argument("--out", type=Path, default=DEFAULT_OUT, help="the packaging folder to write into")
    args = parser.parse_args(argv)
    for name, path in make_all(args.out).items():
        print(f"{name}: {path}")
    return 0


if __name__ == "__main__":
    sys.exit(main())

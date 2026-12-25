#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
"""Make the Windows, Linux and Mac icons from the drawing in tools/store/make_app_icon.py.

    python3 tools/store/make_desktop_icons.py [--out apps/app/packaging]

Writes windows/field-test.ico (the program, its installer and its shortcut) and linux/icons/<size>.png (the icon theme)
and macos/field-test.icns (the bundle).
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
MAC_SIZES = (32, 64, 128, 256, 512, 1024)
# Apple's grid: the plate is 824 of 1024 wide, with room around it for the shadow, and its corners have a radius of 185.4.
MAC_PLATE = 824 / 1024
MAC_CORNER = 185.4 / 824
CORNER = 0.2  # the radius of a corner, as a part of the side
SUPERSAMPLE = 4


def draw_rounded(corner: float = CORNER) -> Image.Image:
    """The icon at its full size with rounded, transparent corners."""
    icon = make_app_icon.draw_icon().convert("RGBA")
    side = icon.width
    mask = Image.new("L", (side * SUPERSAMPLE, side * SUPERSAMPLE), 0)
    ImageDraw.Draw(mask).rounded_rectangle(
        [0, 0, side * SUPERSAMPLE - 1, side * SUPERSAMPLE - 1], radius=int(side * SUPERSAMPLE * corner), fill=255
    )
    icon.putalpha(mask.resize((side, side), Image.Resampling.LANCZOS))
    return icon


def draw_mac() -> Image.Image:
    """The icon on Apple's grid, 1024 px wide."""
    side = MAC_SIZES[-1]
    plate = round(side * MAC_PLATE)
    picture = Image.new("RGBA", (side, side), (0, 0, 0, 0))
    edge = (side - plate) // 2
    picture.paste(draw_rounded(MAC_CORNER).resize((plate, plate), Image.Resampling.LANCZOS), (edge, edge))
    return picture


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
    mac = draw_mac()
    paths["macos"] = out / "macos" / "field-test.icns"
    paths["macos"].parent.mkdir(parents=True, exist_ok=True)
    mac.save(
        paths["macos"],
        format="ICNS",
        append_images=[mac.resize((size, size), Image.Resampling.LANCZOS) for size in MAC_SIZES[:-1]],
    )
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

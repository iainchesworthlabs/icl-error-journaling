# SPDX-License-Identifier: GPL-3.0-or-later
"""Tests for tools/store/make_desktop_icons.py and the icons in apps/app/packaging/{windows,linux,macos} (label: unit).

Run with: python3 -m unittest discover -s tools/tests -v
"""

from __future__ import annotations

import sys
import tempfile
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools" / "store"))

try:
    import make_desktop_icons as desktop
    from PIL import Image, ImageChops
except ImportError:  # Pillow is not installed
    desktop = None

PACKAGING = ROOT / "apps" / "app" / "packaging"


@unittest.skipIf(desktop is None, "Pillow is not installed (pip install -r requirements/store.txt)")
class DesktopIconsTest(unittest.TestCase):
    def assert_same_picture(self, committed: Image.Image, made: Image.Image, name: str) -> None:
        self.assertEqual(committed.size, made.size, name)
        difference = ImageChops.difference(committed.convert("RGBA"), made.convert("RGBA"))
        self.assertLessEqual(
            max(high for _, high in difference.getextrema()),
            2,
            f"{name} is not what make_desktop_icons.py writes; run it again",
        )

    def test_the_committed_files_are_what_the_script_writes(self) -> None:
        with tempfile.TemporaryDirectory() as folder:
            for name, made in desktop.make_all(Path(folder)).items():
                committed = PACKAGING / made.relative_to(folder)
                with Image.open(committed) as left, Image.open(made) as right:
                    self.assert_same_picture(left, right, name)

    def test_the_windows_icon_holds_every_size(self) -> None:
        with Image.open(PACKAGING / "windows" / "field-test.ico") as icon:
            self.assertEqual(icon.info["sizes"], {(size, size) for size in desktop.ICO_SIZES})

    def test_the_mac_icon_is_a_plate_with_room_around_it(self) -> None:
        with Image.open(PACKAGING / "macos" / "field-test.icns") as icon:
            self.assertIn((512, 512, 2), icon.info["sizes"])
            icon.load()
            side = icon.width
            self.assertEqual(icon.getpixel((side // 2, side // 20))[3], 0)
            self.assertEqual(icon.getpixel((side // 2, side // 2))[3], 255)

    def test_the_corners_are_transparent_and_the_middle_is_not(self) -> None:
        with Image.open(PACKAGING / "linux" / "icons" / "256.png") as icon:
            self.assertEqual(icon.getpixel((0, 0))[3], 0)
            self.assertEqual(icon.getpixel((128, 128))[3], 255)


if __name__ == "__main__":
    unittest.main()

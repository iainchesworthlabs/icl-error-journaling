# SPDX-License-Identifier: GPL-3.0-or-later
"""Tests for tools/ci/check_desktop_package.py (label: unit): the parsing and the rules, over made-up listings.

Run with: python3 -m unittest discover -s tools/tests -v
"""

from __future__ import annotations

import sys
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools" / "ci"))

import check_desktop_package as check  # noqa: E402

LINUX = [
    "usr/bin/field-test",
    "usr/lib/field-test/bin/field-test",
    "usr/lib/field-test/lib/libQt6Core.so.6",
    "usr/lib/field-test/qml/QtQuick/qmldir",
    "usr/lib/field-test/plugins/sqldrivers/libqsqlite.so",
    "usr/lib/field-test/plugins/platforms/libqxcb.so",
    "usr/share/applications/com.iainchesworthlabs.fieldtest.desktop",
    "usr/share/metainfo/com.iainchesworthlabs.fieldtest.metainfo.xml",
    "usr/share/mime/packages/com.iainchesworthlabs.fieldtest.xml",
    "usr/share/icons/hicolor/256x256/apps/com.iainchesworthlabs.fieldtest.png",
    "usr/share/doc/field-test/LICENSE",
    "usr/share/doc/field-test/THIRD-PARTY-NOTICES.txt",
    "usr/share/doc/field-test/SOURCE.txt",
]


class NamesTest(unittest.TestCase):
    def test_a_complete_package_has_no_problem(self) -> None:
        self.assertEqual(check.check_names(LINUX, check.LINUX_REQUIRED, check.LINUX_REFUSED), [])

    def test_each_missing_file_is_named(self) -> None:
        for name in LINUX:
            rest = [other for other in LINUX if other != name]
            self.assertEqual(len(check.check_names(rest, check.LINUX_REQUIRED, check.LINUX_REFUSED)), 1, name)

    def test_what_must_not_ship_is_refused(self) -> None:
        for name in ("usr/lib/field-test/plugins/qmltooling/libqmldbg_server.so", "usr/plugins/x.so",
                     "usr/lib/field-test/plugins/platformthemes/libqgtk3.so",
                     "usr/lib/field-test/plugins/tls/libqopensslbackend.so",
                     "usr/lib/field-test/plugins/sqldrivers/libqsqlpsql.so"):
            self.assertEqual(len(check.check_names([*LINUX, name], check.LINUX_REQUIRED, check.LINUX_REFUSED)), 1, name)

    def test_the_windows_runtime_installer_is_refused(self) -> None:
        problems = check.check_names(["bin/vc_redist.x64.exe"], {}, check.WINDOWS_REFUSED)
        self.assertEqual(len(problems), 1)


class ParsingTest(unittest.TestCase):
    def test_dpkg_contents(self) -> None:
        text = (
            "drwxr-xr-x root/root         0 2026-12-23 10:00 ./usr/bin/\n"
            "lrwxrwxrwx root/root         0 2026-12-23 10:00 ./usr/bin/field-test -> ../lib/field-test/bin/field-test\n"
            "-rw-r--r-- root/root       120 2026-12-23 10:00 ./usr/share/a file.txt\n"
        )
        self.assertEqual(check.parse_dpkg_contents(text), ["usr/bin/field-test", "usr/share/a file.txt"])

    def test_7z_listing(self) -> None:
        self.assertEqual(check.parse_7z_listing("Path = bin\\field-test.exe\nSize = 3\nPath = qml\\QtQuick\\qmldir\n"),
                         ["bin/field-test.exe", "qml/QtQuick/qmldir"])

    def test_ldd(self) -> None:
        text = (
            "\tlinux-vdso.so.1 (0x00007ffd)\n"
            "\tlibGL.so.1 => /lib/x86_64-linux-gnu/libGL.so.1 (0x00007f)\n"
            "\tlibgone.so.2 => not found\n"
        )
        self.assertEqual(check.parse_ldd(text), (["/lib/x86_64-linux-gnu/libGL.so.1"], ["libgone.so.2"]))

    def test_depends(self) -> None:
        self.assertEqual(check.parse_depends("libc6 (>= 2.39), libgl1 | mesa, libx11-6:amd64\n"), {"libc6", "libgl1", "libx11-6"})

    def test_a_t64_name_is_the_old_package(self) -> None:
        self.assertEqual(check.without_t64("libglib2.0-0t64"), "libglib2.0-0")

    def test_the_libstdcxx_floor(self) -> None:
        text = "(GLIBCXX_3.4.33) a\n(GLIBCXX_3.4.34) b\n(GLIBCXX_3.4) c\n(CXXABI_1.3.15) d\n(CXXABI_1.3.16) e\n"
        self.assertEqual(check.newer_than_floor(text), ["CXXABI_1.3.16", "GLIBCXX_3.4.34"])


if __name__ == "__main__":
    unittest.main()

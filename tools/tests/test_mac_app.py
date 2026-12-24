# SPDX-License-Identifier: GPL-3.0-or-later
"""Tests for tools/ci/check_mac_app.py and the files of apps/app/packaging/macos (label: unit).

Run with: python3 -m unittest discover -s tools/tests -v
"""

from __future__ import annotations

import plistlib
import re
import sys
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools" / "ci"))

import check_mac_app as mac  # noqa: E402

PACKAGING = ROOT / "apps" / "app" / "packaging" / "macos"

FILES = [
    "Contents/MacOS/field-test",
    "Contents/Frameworks/QtCore.framework/Versions/A/QtCore",
    "Contents/Resources/qml/QtQuick/qmldir",
    "Contents/PlugIns/sqldrivers/libqsqlite.dylib",
    "Contents/PlugIns/platforms/libqcocoa.dylib",
    "Contents/Resources/field-test.icns",
    "Contents/Resources/PrivacyInfo.xcprivacy",
    "Contents/Resources/doc/LICENSE",
    "Contents/Resources/doc/THIRD-PARTY-NOTICES.txt",
    "Contents/Resources/doc/SOURCE.txt",
    "Contents/_CodeSignature/CodeResources",
]

LOAD_COMMANDS = """\
Load command 9
      cmd LC_BUILD_VERSION
  cmdsize 32
 platform 1
    minos 14.4
      sdk 26.0
   ntools 1
Load command 10
      cmd LC_SOURCE_VERSION
  cmdsize 16
  version 0.0
"""


def filled_plist() -> dict:
    """The template with the values that the build gives it."""
    values = {
        "MACOSX_BUNDLE_EXECUTABLE_NAME": "field-test",
        "MACOSX_BUNDLE_GUI_IDENTIFIER": mac.APPLICATION_ID,
        "MACOSX_BUNDLE_BUNDLE_NAME": "Field Test",
        "MACOSX_BUNDLE_SHORT_VERSION_STRING": "1.2.3",
        "MACOSX_BUNDLE_BUNDLE_VERSION": "45",
        "MACOSX_BUNDLE_ICON_FILE": "field-test.icns",
        "CMAKE_OSX_DEPLOYMENT_TARGET": "14.4",
        "MACOSX_BUNDLE_COPYRIGHT": "Copyright",
    }
    text = (PACKAGING / "Info.plist.in").read_text(encoding="utf-8")
    return plistlib.loads(re.sub(r"\$\{(\w+)\}", lambda match: values[match.group(1)], text).encode())


class MacAppTest(unittest.TestCase):
    def test_a_whole_bundle_has_no_problem_and_a_missing_file_is_one(self) -> None:
        self.assertEqual(mac.check_names(FILES, mac.REQUIRED, mac.REFUSED), [])
        self.assertEqual(len(mac.check_names(FILES[1:], mac.REQUIRED, mac.REFUSED)), 1)

    def test_what_must_not_ship_is_refused(self) -> None:
        for name in ("qmltooling/libqmldbg_tcp.dylib", "tls/libqopensslbackend.dylib", "sqldrivers/libqsqlodbc.dylib"):
            with self.subTest(name):
                names = [*FILES, f"Contents/PlugIns/{name}"]
                self.assertEqual(len(mac.check_names(names, mac.REQUIRED, mac.REFUSED)), 1)

    def test_the_template_gives_a_property_list_that_passes(self) -> None:
        self.assertEqual(mac.check_plist(filled_plist(), "1.2.3"), [])

    def test_a_property_list_with_mistakes_is_refused(self) -> None:
        plist = filled_plist()
        plist["LSMinimumSystemVersion"] = ""
        plist["NSCameraUsageDescription"] = "Why"
        self.assertEqual(len(mac.check_plist(plist, "1.2.4")), 3)

    def test_the_category_is_the_one_of_the_store_record(self) -> None:
        category = (ROOT / "store/appstore/primary_category.txt").read_text(encoding="utf-8").strip().lower()
        self.assertEqual(filled_plist()["LSApplicationCategoryType"], f"public.app-category.{category}")

    def test_a_setup_file_has_the_type_of_the_iphone_app(self) -> None:
        text = (ROOT / "apps/app/packaging/ios/Info.plist.in").read_text(encoding="utf-8")
        iphone = plistlib.loads(re.sub(r"\$\{\w+\}", "x", text).encode())
        mac_app = filled_plist()
        self.assertEqual(mac_app["UTExportedTypeDeclarations"], iphone["UTExportedTypeDeclarations"])
        self.assertIn(mac_app["CFBundleDocumentTypes"][0], iphone["CFBundleDocumentTypes"])

    def test_the_committed_icon_has_the_store_picture(self) -> None:
        self.assertIn("ic10", mac.icon_types((PACKAGING / "field-test.icns").read_bytes()))
        self.assertEqual(mac.icon_types(b"not an icon"), set())

    def test_links_to_the_bundle_and_the_system_pass_and_others_do_not(self) -> None:
        output = (
            "Field Test.app/Contents/MacOS/field-test:\n"
            "\t@rpath/QtCore.framework/Versions/A/QtCore (compatibility version 6.0.0, current version 6.12.0)\n"
            "\t/usr/lib/libSystem.B.dylib (compatibility version 1.0.0, current version 1356.0.0)\n"
            "\t/opt/homebrew/lib/libpcre2-16.0.dylib (compatibility version 11.0.0, current version 11.0.0)\n"
        )
        self.assertEqual(mac.linked_outside(output), ["/opt/homebrew/lib/libpcre2-16.0.dylib"])

    def test_the_oldest_system_is_read_from_the_load_commands(self) -> None:
        self.assertEqual(mac.minimum_systems(LOAD_COMMANDS), ["14.4"])
        old = "      cmd LC_VERSION_MIN_MACOSX\n  cmdsize 16\n  version 10.15\n      sdk 11.0\n"
        self.assertEqual(mac.minimum_systems(old), ["10.15"])
        self.assertGreater(mac.version_of("26.0"), mac.version_of("14.4"))
        self.assertEqual(mac.version_of("14.0"), mac.version_of("14"))

    def test_the_sandbox_is_on_and_nothing_is_added_to_it(self) -> None:
        wanted = plistlib.loads((PACKAGING / "field-test.entitlements").read_bytes())
        self.assertIs(wanted["com.apple.security.app-sandbox"], True)
        self.assertFalse([key for key in wanted if "network" in key])
        self.assertEqual(mac.check_entitlements({**wanted, "com.apple.application-identifier": "T.id"}, wanted), [])
        self.assertEqual(len(mac.check_entitlements({**wanted, "com.apple.security.network.client": True}, wanted)), 1)
        self.assertEqual(len(mac.check_entitlements({}, wanted)), len(wanted))

    def test_a_store_build_names_the_application_and_its_team(self) -> None:
        team, identifier = "com.apple.developer.team-identifier", "com.apple.application-identifier"
        self.assertEqual(mac.check_store_entitlements({team: "T1", identifier: f"T1.{mac.APPLICATION_ID}"}), [])
        self.assertEqual(len(mac.check_store_entitlements({team: "T2", identifier: f"T1.{mac.APPLICATION_ID}"})), 1)
        self.assertEqual(len(mac.check_store_entitlements({})), 1)

    def test_a_store_build_carries_its_profile(self) -> None:
        names = ["Contents/embedded.provisionprofile"]
        self.assertEqual(mac.check_names(names, mac.STORE_REQUIRED, mac.REFUSED), [])
        self.assertEqual(len(mac.check_names([], mac.STORE_REQUIRED, mac.REFUSED)), 1)


if __name__ == "__main__":
    unittest.main()

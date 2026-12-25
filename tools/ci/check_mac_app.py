#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
"""Look inside Field Test.app, the counterpart of check_desktop_package.py and packaging/ios/verify_app.sh.

    python3 tools/ci/check_mac_app.py "Field Test.app" --version 1.0.1 [--store]

It checks:
- that Qt, the platform plugin, the QML modules, the icon, the privacy manifest and the licence files are there, and that the
  QML debugger, network plugins and the database drivers that Apple refuses are not;
- the property list: the keys that App Store Connect asks for, and the version;
- the icon has the 1024 px picture that the store needs;
- every program and library is for Apple silicon, runs on the oldest macOS that the property list names, and links only
  the bundle and the system;
- the program carries no Tracy profiler;
- the signature is whole, and its entitlements are exactly those of packaging/macos/field-test.entitlements;
- with --store, the provisioning profile is in the bundle and the entitlements name its identifier and team, as TestFlight asks.

It needs a Mac (otool, lipo, codesign). The parsing is pure and tested in tools/tests/test_mac_app.py; only the functions
that call `run` use the tools. Whether Apple accepts Qt's own use of the system is known only after an upload.
"""

from __future__ import annotations

import argparse
import plistlib
import re
import struct
import sys
from pathlib import Path

from check_desktop_package import APPLICATION_ID, check_names, run

ROOT = Path(__file__).resolve().parents[2]
ENTITLEMENTS = ROOT / "apps/app/packaging/macos/field-test.entitlements"
# What a signature with a certificate adds, from the provisioning profile.
PROFILE_ENTITLEMENTS = {"com.apple.application-identifier", "com.apple.developer.team-identifier"}
MACH_O_MAGIC = {b"\xcf\xfa\xed\xfe", b"\xca\xfe\xba\xbe", b"\xca\xfe\xba\xbf"}

REQUIRED = {
    "the program": r"^Contents/MacOS/field-test$",
    "Qt": r"^Contents/Frameworks/QtCore\.framework/",
    "the QML modules": r"^Contents/Resources/qml/QtQuick/",
    "the SQLite driver": r"^Contents/PlugIns/sqldrivers/libqsqlite\.dylib$",
    "the Mac platform plugin": r"^Contents/PlugIns/platforms/libqcocoa\.dylib$",
    "the icon": r"^Contents/Resources/field-test\.icns$",
    "the privacy manifest": r"^Contents/Resources/PrivacyInfo\.xcprivacy$",
    "the licence": r"^Contents/Resources/doc/LICENSE$",
    "the third-party notices": r"^Contents/Resources/doc/THIRD-PARTY-NOTICES\.txt$",
    "the source note": r"^Contents/Resources/doc/SOURCE\.txt$",
    "the signature": r"^Contents/_CodeSignature/CodeResources$",
}
STORE_REQUIRED = {"the provisioning profile": r"^Contents/embedded\.provisionprofile$"}
REFUSED = {
    "the QML debugger": r"PlugIns/qmltooling",
    "a network plugin": r"PlugIns/(tls|networkinformation)/",
    "a database driver that is not SQLite": r"sqldrivers/libqsql(?!ite)",
}
PLIST = {
    "CFBundleIdentifier": APPLICATION_ID,
    "CFBundleName": "Field Test",
    "CFBundleExecutable": "field-test",
    "CFBundleIconFile": "field-test.icns",
    "CFBundlePackageType": "APPL",
    "LSApplicationCategoryType": "public.app-category.productivity",
    "LSMultipleInstancesProhibited": True,
    "ITSAppUsesNonExemptEncryption": False,
}


def version_of(text: str) -> tuple[int, ...]:
    """14.4 and 14.4.0 are the same version."""
    parts = [int(part) for part in text.split(".")]
    while parts and parts[-1] == 0:
        parts.pop()
    return tuple(parts)


def check_plist(plist: dict, version: str) -> list[str]:
    wanted = {**PLIST, "CFBundleShortVersionString": version}
    problems = [f"{key} is {plist.get(key)!r}, not {value!r}" for key, value in wanted.items() if plist.get(key) != value]
    for key in ("CFBundleVersion", "LSMinimumSystemVersion"):
        if not re.fullmatch(r"\d+(\.\d+){0,2}", str(plist.get(key, ""))):
            problems.append(f"{key} is {plist.get(key)!r}, which is not a version")
    problems += [f"{key}: the application asks for no permission" for key in plist if key.endswith("UsageDescription")]
    return problems


def icon_types(data: bytes) -> set[str]:
    """The types of the pictures in an .icns file. ic10 is the 1024 px one."""
    if data[:4] != b"icns":
        return set()
    types, offset = set(), 8
    while offset + 8 <= len(data):
        kind, length = struct.unpack(">4sI", data[offset : offset + 8])
        if length < 8:
            break
        types.add(kind.decode("latin-1"))
        offset += length
    return types


def linked_outside(otool: str) -> list[str]:
    """The libraries in `otool -L` output that are in neither the bundle nor the system."""
    allowed = ("@rpath/", "@executable_path/", "@loader_path/", "/usr/lib/", "/System/Library/")
    names = [line.strip().split(" (")[0] for line in otool.splitlines() if line.startswith("\t")]
    return sorted({name for name in names if not name.startswith(allowed)})


def minimum_systems(otool: str) -> list[str]:
    """The oldest macOS of each part, from `otool -l` output (LC_BUILD_VERSION, or LC_VERSION_MIN_MACOSX of old code)."""
    found = re.findall(r"cmd LC_BUILD_VERSION\n(?:.*\n)*?\s*minos (\S+)", otool)
    return found + re.findall(r"cmd LC_VERSION_MIN_MACOSX\n(?:.*\n)*?\s*version (\S+)", otool)


def check_entitlements(signed: dict, wanted: dict) -> list[str]:
    problems = [f"the entitlement {key} is {signed.get(key)!r}, not {value!r}" for key, value in wanted.items() if signed.get(key) != value]
    extra = sorted(set(signed) - set(wanted) - PROFILE_ENTITLEMENTS)
    return problems + [f"the signature carries the entitlement {key}" for key in extra]


def check_store_entitlements(signed: dict) -> list[str]:
    """The two that TestFlight asks for: <team>.<bundle id>, and the same team."""
    team = str(signed.get("com.apple.developer.team-identifier") or "")
    identifier = signed.get("com.apple.application-identifier")
    if team and identifier == f"{team}.{APPLICATION_ID}":
        return []
    return [f"the signature names the application {identifier!r} and the team {team!r}, not <team>.{APPLICATION_ID} and that team"]


def mach_o_files(app: Path) -> list[Path]:
    found = []
    for path in sorted(app.rglob("*")):
        if path.is_file() and not path.is_symlink():
            with path.open("rb") as file:
                if file.read(4) in MACH_O_MAGIC:
                    found.append(path)
    return found


def check_mach_o(app: Path, oldest: str) -> list[str]:
    problems = []
    for path in mach_o_files(app):
        name = path.relative_to(app)
        if "arm64" not in run("lipo", "-archs", str(path)).split():
            problems.append(f"{name} is not for Apple silicon")
            continue
        problems += [f"{name} links {library}" for library in linked_outside(run("otool", "-arch", "arm64", "-L", str(path)))]
        for minimum in minimum_systems(run("otool", "-arch", "arm64", "-l", str(path))):
            if version_of(minimum) > version_of(oldest):
                problems.append(f"{name} needs macOS {minimum}, and the property list says {oldest}")
    return problems


def check_app(app: Path, version: str, store: bool = False) -> list[str]:
    names = [path.relative_to(app).as_posix() for path in app.rglob("*") if not path.is_dir()]
    problems = check_names(names, {**REQUIRED, **(STORE_REQUIRED if store else {})}, REFUSED)
    if problems:
        return problems
    plist = plistlib.loads((app / "Contents/Info.plist").read_bytes())
    problems += check_plist(plist, version)
    if "ic10" not in icon_types((app / "Contents/Resources/field-test.icns").read_bytes()):
        problems.append("the icon has no 1024 px picture")
    problems += check_mach_o(app, str(plist.get("LSMinimumSystemVersion") or "0"))
    if re.search(rb"TracyProfiler|___tracy_", (app / "Contents/MacOS/field-test").read_bytes()):
        problems.append("the program carries the Tracy profiler")
    run("codesign", "--verify", "--deep", "--strict", str(app))
    signed = run("codesign", "-d", "--entitlements", "-", "--xml", str(app))
    entitlements = plistlib.loads(signed.encode()) if signed.strip() else {}
    problems += check_entitlements(entitlements, plistlib.loads(ENTITLEMENTS.read_bytes()))
    if store:
        problems += check_store_entitlements(entitlements)
    return problems


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description=__doc__.split("\n", 1)[0])
    parser.add_argument("app", type=Path)
    parser.add_argument("--version", required=True, help="the version of the project")
    parser.add_argument("--store", action="store_true", help="signed with a certificate and a profile, for TestFlight")
    args = parser.parse_args(argv)
    problems = check_app(args.app, args.version, args.store)
    for problem in problems:
        print(f"error: {args.app.name}: {problem}", file=sys.stderr)
    if not problems:
        print(f"{args.app.name}: ok")
    return 1 if problems else 0


if __name__ == "__main__":
    sys.exit(main())

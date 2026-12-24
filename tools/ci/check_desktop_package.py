#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
"""Look inside the desktop packages, the counterpart of check_android_package.py and packaging/ios/verify_app.sh.

    python3 tools/ci/check_desktop_package.py PACKAGE [PACKAGE ...]

For a .deb, a .rpm and a Windows installer (.exe) it checks that Qt, the platform plugin, the QML modules, the icon data and
the licence files are there, and that the QML debugger, network plugins and Microsoft's runtime installer are not.

For a .deb it also reads every program and library in it and refuses:
- a system library that is not found, or whose Debian package `Depends` neither names nor brings in;
- a libstdc++ newer than that of Ubuntu 24.04 (the shared action check-glibc-floor does the same for glibc).

It needs dpkg, ldd, objdump and apt-cache for a .deb, rpm for a .rpm and 7-Zip for an installer. The parsing is pure and
tested in tools/tests/test_desktop_package.py; only the functions that call `run` use the tools.
"""

from __future__ import annotations

import argparse
import re
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path

APPLICATION_ID = "com.iainchesworthlabs.fieldtest"
# GCC 14's libstdc++, which Ubuntu 24.04 has.
STDCXX_FLOOR = {"GLIBCXX": (3, 4, 33), "CXXABI": (1, 3, 15)}

LINUX_REQUIRED = {
    "the program": r"usr/lib/field-test/bin/field-test$",
    "the link in /usr/bin": r"usr/bin/field-test$",
    "Qt": r"usr/lib/field-test/lib/libQt6Core\.so",
    "the QML modules": r"usr/lib/field-test/qml/QtQuick/",
    "the SQLite driver": r"usr/lib/field-test/plugins/sqldrivers/libqsqlite\.so$",
    "the xcb platform plugin": r"usr/lib/field-test/plugins/platforms/libqxcb\.so$",
    "the desktop entry": rf"usr/share/applications/{re.escape(APPLICATION_ID)}\.desktop$",
    "the AppStream metadata": rf"usr/share/metainfo/{re.escape(APPLICATION_ID)}\.metainfo\.xml$",
    "the type of a setup file": rf"usr/share/mime/packages/{re.escape(APPLICATION_ID)}\.xml$",
    "the 256 px icon": rf"usr/share/icons/hicolor/256x256/apps/{re.escape(APPLICATION_ID)}\.png$",
    "the licence": r"usr/share/doc/field-test/LICENSE$",
    "the third-party notices": r"usr/share/doc/field-test/THIRD-PARTY-NOTICES\.txt$",
    "the source note": r"usr/share/doc/field-test/SOURCE\.txt$",
}
LINUX_REFUSED = {
    "the QML debugger": r"plugins/qmltooling",
    "the GTK theme": r"libqgtk3\.so",
    "a network plugin": r"plugins/(tls|networkinformation)/",
    "a database driver that is not SQLite": r"plugins/sqldrivers/libqsql(?!ite)",
    "a file outside /usr/bin, /usr/lib and /usr/share": r"^usr/(?!bin/|lib/|share/)[^/]+",
}
WINDOWS_REQUIRED = {
    "the program": r"bin/field-test\.exe$",
    "Qt": r"bin/Qt6Core\.dll$",
    "the QML modules": r"qml/QtQuick/",
    "the SQLite driver": r"sqldrivers/qsqlite\.dll$",
    "the Windows platform plugin": r"platforms/qwindows\.dll$",
    "the C++ runtime": r"bin/vcruntime140\.dll$",
    "the licence": r"share/doc/field-test/LICENSE$",
    "the third-party notices": r"share/doc/field-test/THIRD-PARTY-NOTICES\.txt$",
    "the source note": r"share/doc/field-test/SOURCE\.txt$",
}
WINDOWS_REFUSED = {
    "the QML debugger": r"qmltooling",
    "Microsoft's runtime installer": r"vc_redist",
    "a network plugin": r"(^|/)(tls|networkinformation)/",
    "a database driver that is not SQLite": r"sqldrivers/qsql(?!ite)",
}


def check_names(names: list[str], required: dict[str, str], refused: dict[str, str]) -> list[str]:
    """Problems with the list of files of a package. The names have forward slashes and no leading ./ or /."""
    problems = [
        f"{what} is missing ({pattern})"
        for what, pattern in required.items()
        if not any(re.search(pattern, name) for name in names)
    ]
    for what, pattern in refused.items():
        found = next((name for name in names if re.search(pattern, name)), None)
        if found is not None:
            problems.append(f"{what} is in the package: {found}")
    return problems


def parse_dpkg_contents(text: str) -> list[str]:
    """The files of `dpkg-deb -c` output: mode, owner, size, date, time, ./name [-> target]. Folders are left out."""
    names = []
    for line in text.splitlines():
        parts = line.split(maxsplit=5)
        if len(parts) == 6 and not parts[0].startswith("d"):
            names.append(parts[5].split(" -> ")[0].removeprefix("./"))
    return names


def parse_7z_listing(text: str) -> list[str]:
    """The names of `7z l -slt` output, with forward slashes."""
    return [line.removeprefix("Path = ").replace("\\", "/") for line in text.splitlines() if line.startswith("Path = ")]


def parse_ldd(text: str) -> tuple[list[str], list[str]]:
    """The paths that `ldd` found, and the libraries that it did not find."""
    found, missing = [], []
    for line in text.splitlines():
        name, arrow, target = line.strip().partition(" => ")
        if not arrow:
            continue
        if target.startswith("not found"):
            missing.append(name)
        elif target.startswith("/"):
            found.append(target.split(" (")[0])
    return found, missing


def parse_depends(text: str) -> set[str]:
    """The package names of a Depends field, without versions; the first of alternatives."""
    names = set()
    for item in text.replace("\n", " ").split(","):
        name = re.sub(r"\(.*?\)", "", item.split("|")[0]).strip().split(":")[0]
        if name:
            names.add(name)
    return names


def without_t64(name: str) -> str:
    """Debian renamed libraries for 64-bit time (libglib2.0-0t64), and the old name still installs the new one."""
    return name.removesuffix("t64")


def newer_than_floor(symbols: str) -> list[str]:
    """The libstdc++ symbol versions in `objdump -T` output that are above the floor."""
    problems = set()
    for family, floor in STDCXX_FLOOR.items():
        for match in re.finditer(rf"\b{family}_(\d+(?:\.\d+)+)", symbols):
            if tuple(int(part) for part in match.group(1).split(".")) > floor:
                problems.add(match.group(0))
    return sorted(problems)


def run(*command: str, env: dict[str, str] | None = None, check: bool = True) -> str:
    result = subprocess.run(command, capture_output=True, text=True, env=env, check=False)
    if check and result.returncode != 0:
        raise RuntimeError(f"{' '.join(command)} failed ({result.returncode}): {result.stderr.strip()}")
    return result.stdout


def elf_files(folder: Path) -> list[Path]:
    found = []
    for path in sorted(folder.rglob("*")):
        if path.is_file() and not path.is_symlink():
            with path.open("rb") as file:
                if file.read(4) == b"\x7fELF":
                    found.append(path)
    return found


def check_deb_files(package: Path) -> list[str]:
    problems = []
    with tempfile.TemporaryDirectory() as folder:
        root = Path(folder).resolve()
        run("dpkg-deb", "-x", str(package), str(root))
        env = {"PATH": "/usr/sbin:/usr/bin:/sbin:/bin", "LC_ALL": "C", "LD_LIBRARY_PATH": str(root / "usr/lib/field-test/lib")}
        system: dict[str, str] = {}
        for path in elf_files(root):
            name = path.relative_to(root)
            libraries, missing = parse_ldd(run("ldd", str(path), env=env, check=False))
            problems += [f"{name} needs {library}, which nothing provides" for library in missing]
            problems += [f"{name} needs {version}" for version in newer_than_floor(run("objdump", "-T", str(path), check=False))]
            for library in libraries:
                if not Path(library).resolve().is_relative_to(root):
                    system.setdefault(str(Path(library).resolve()), str(name))
        provided = set()
        for depend in parse_depends(run("dpkg-deb", "-f", str(package), "Depends")):
            for candidate in (depend, f"{depend}t64"):
                provided.add(without_t64(candidate))
                listing = run("apt-cache", "depends", "--recurse", "--no-recommends", "--no-suggests", "--no-conflicts",
                              "--no-breaks", "--no-replaces", "--no-enhances", candidate, check=False)
                provided |= {without_t64(line.split(":")[0]) for line in listing.splitlines() if re.match(r"[a-z0-9]", line)}
        for library, user in sorted(system.items()):
            owner = run("dpkg", "-S", library, check=False).split(":")[0]
            if owner and without_t64(owner) not in provided:
                problems.append(f"{user} links {library} of {owner}, which Depends neither names nor brings in")
    return problems


def check_package(package: Path) -> list[str]:
    if package.suffix == ".deb":
        names = parse_dpkg_contents(run("dpkg-deb", "-c", str(package)))
        return check_names(names, LINUX_REQUIRED, LINUX_REFUSED) + check_deb_files(package)
    if package.suffix == ".rpm":
        # rpm lists folders too, and a folder of ours directly in /usr would be a mistake as well.
        names = [name.removeprefix("/") for name in run("rpm", "-qlp", str(package)).splitlines()]
        return check_names(names, LINUX_REQUIRED, LINUX_REFUSED)
    if package.suffix == ".exe":
        seven_zip = shutil.which("7z") or r"C:\Program Files\7-Zip\7z.exe"
        return check_names(parse_7z_listing(run(seven_zip, "l", "-slt", str(package))), WINDOWS_REQUIRED, WINDOWS_REFUSED)
    return [f"{package.suffix or 'a file with no extension'} is not a package this script knows"]


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description=__doc__.split("\n", 1)[0])
    parser.add_argument("packages", nargs="+", type=Path)
    args = parser.parse_args(argv)
    status = 0
    for package in args.packages:
        problems = check_package(package)
        for problem in problems:
            print(f"error: {package.name}: {problem}", file=sys.stderr)
        if problems:
            status = 1
        else:
            print(f"{package.name}: ok")
    return status


if __name__ == "__main__":
    sys.exit(main())

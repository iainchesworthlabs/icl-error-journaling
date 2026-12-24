#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
"""Keep the per-platform implementations of the bridge in step.

    python3 tools/ci/check_platform_layout.py [--root .]

Every `src/platform/ios/<name>.mm` needs a `<name>.cpp` in every sibling platform directory (desktop/, android/ and any
other) and the reverse, and a
`.mm` file may exist only in a directory `platform/ios` or `platform/macos`. Only a `src/platform` directory that holds
both `ios/` and `desktop/` is paired (the bridge); the storage library selects its per-OS files in its own CMake. A file named in INTERNAL is private to its platform
(a helper shared by that platform's implementations) and needs no sibling. See docs/architecture.md, "Platform code".
"""

from __future__ import annotations

import argparse
import sys
from pathlib import Path

# Helpers private to one platform directory: top_view_controller is shared by the iOS share sheet and document picker.
INTERNAL = {"top_view_controller"}
# The directory of the platform that holds .mm files. Its siblings hold .cpp files with the same stems.
IOS = "ios"
MACOS = "macos"
DESKTOP = "desktop"
SOURCE_ROOTS = ("libs", "apps")
SKIP_PARTS = {"build", ".git", "vcpkg_installed", ".icl-infra"}


def platform_dirs(root: Path) -> list[Path]:
    """The `src/platform` directories laid out as ios/ plus desktop/ (the bridge). Other layouts, such as the storage
    library's per-OS directories with their own CMake selection, are not covered by this pairing rule."""
    found = []
    for top in SOURCE_ROOTS:
        base = root / top
        if not base.is_dir():
            continue
        for path in base.rglob("platform"):
            relative = path.relative_to(root).parts
            if not path.is_dir() or path.parent.name != "src" or not SKIP_PARTS.isdisjoint(relative):
                continue
            if (path / IOS).is_dir() and (path / DESKTOP).is_dir():
                found.append(path)
    return sorted(found)


def stems(directory: Path, suffix: str) -> set[str]:
    return {p.stem for p in directory.glob(f"*{suffix}") if p.is_file()} - INTERNAL


def check_platform_dir(platform: Path) -> list[str]:
    """Problems with one `src/platform` directory."""
    problems = []
    siblings = [d for d in sorted(platform.iterdir()) if d.is_dir() and d.name != IOS]
    ios = platform / IOS
    ios_stems = stems(ios, ".mm") if ios.is_dir() else set()
    for name in sorted(ios_stems):
        for sibling in siblings:
            if name not in stems(sibling, ".cpp"):
                problems.append(f"{ios / (name + '.mm')}: no {name}.cpp in {sibling}")
    for sibling in siblings:
        for name in sorted(stems(sibling, ".cpp") - ios_stems):
            problems.append(f"{sibling / (name + '.cpp')}: no {name}.mm in {ios}")
    return problems


def mm_files(root: Path) -> list[Path]:
    found = []
    for top in SOURCE_ROOTS:
        base = root / top
        if base.is_dir():
            found += [path for path in base.rglob("*.mm") if SKIP_PARTS.isdisjoint(path.relative_to(root).parts)]
    return sorted(found)


def well_placed(path: Path) -> bool:
    return path.parent.name in (IOS, MACOS) and path.parent.parent.name == "platform"


def misplaced_mm(root: Path) -> list[str]:
    return [
        f"{path}: a .mm file belongs in platform/{IOS}/ or platform/{MACOS}/"
        for path in mm_files(root)
        if not well_placed(path)
    ]


def arc_covered(root: Path) -> list[str]:
    """Each library that has .mm files, or src/platform/ios, must compile them with -fobjc-arc."""
    directories = {platform / IOS for platform in platform_dirs(root)}
    directories |= {path.parent for path in mm_files(root) if well_placed(path)}
    problems = []
    for directory in sorted(directories):
        # The library is above src/: <library>/src/platform/ios, or <library>/src/<part>/platform/macos.
        library = next((parent.parent for parent in directory.parents if parent.name == "src"), None)
        if library is None:
            continue
        cmake = library / "CMakeLists.txt"
        if not cmake.is_file() or "-fobjc-arc" not in cmake.read_text(encoding="utf-8"):
            problems.append(f"{cmake}: does not compile {directory.relative_to(library)} with -fobjc-arc")
    return problems


def run(root: Path) -> list[str]:
    problems = misplaced_mm(root)
    for platform in platform_dirs(root):
        problems += check_platform_dir(platform)
    problems += arc_covered(root)
    return problems


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("--root", default=str(Path(__file__).resolve().parent.parent.parent))
    args = parser.parse_args(argv)
    problems = run(Path(args.root))
    for problem in problems:
        print(f"error: {problem}", file=sys.stderr)
    return 1 if problems else 0


if __name__ == "__main__":
    sys.exit(main())

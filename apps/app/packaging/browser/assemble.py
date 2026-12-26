#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
"""Put the files of the trial in a browser into one folder, which the site serves under app/ (docs/building.md, "The trial in
a browser").

    python3 apps/app/packaging/browser/assemble.py --program build/web-release/apps/app/error-journaling --out <folder>

The WebAssembly file is stored compressed and the page unpacks it, because the site's host compresses only small files. The page
names each file with a mark made from the contents, so that a browser does not mix the files of two versions.
"""

from __future__ import annotations

import argparse
import gzip
import hashlib
import shutil
from pathlib import Path

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[3]
ICON = ROOT / "docs" / "assets" / "img" / "icon-256.png"
PICTURE = ROOT / "docs" / "guide" / "img" / "log-board.png"


def assemble(program: Path, out: Path) -> dict[str, str]:
    """Fill `out`, and return what was put into the page."""
    script = program.with_suffix(".js").read_bytes()
    wasm = program.with_suffix(".wasm").read_bytes()
    loader = (program.parent / "qtloader.js").read_bytes()
    # mtime 0: the same program gives the same file.
    packed = gzip.compress(wasm, compresslevel=9, mtime=0)
    values = {
        "@BUILD@": hashlib.sha256(script + wasm + loader).hexdigest()[:12],
        "@WASM_BYTES@": str(len(packed)),
        "@MEGABYTES@": str(max(1, round((len(packed) + len(script)) / 1_000_000))),
    }
    page = (HERE / "index.html").read_text(encoding="utf-8")
    for mark, value in values.items():
        page = page.replace(mark, value)

    if out.exists():
        shutil.rmtree(out)
    out.mkdir(parents=True)
    (out / "index.html").write_text(page, encoding="utf-8", newline="\n")
    (out / "trial.js").write_bytes((HERE / "trial.js").read_bytes())
    (out / "field-test.js").write_bytes(script)
    (out / "field-test.wasm.gz").write_bytes(packed)
    (out / "qtloader.js").write_bytes(loader)
    shutil.copyfile(ICON, out / "icon.png")
    shutil.copyfile(PICTURE, out / "board.png")
    return values


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--program", type=Path, required=True, help="the program without .js or .wasm")
    parser.add_argument("--out", type=Path, required=True, help="the folder to make; what is in it goes")
    args = parser.parse_args()
    values = assemble(args.program, args.out)
    print(f"trial: {args.out}, {int(values['@WASM_BYTES@']) / 1e6:.1f} MB compressed, build {values['@BUILD@']}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())

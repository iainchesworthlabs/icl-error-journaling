# SPDX-License-Identifier: GPL-3.0-or-later
"""The folder of the trial in a browser (apps/app/packaging/browser/assemble.py)."""

import gzip
import importlib.util
import re
import tempfile
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
SPEC = importlib.util.spec_from_file_location("assemble", ROOT / "apps" / "app" / "packaging" / "browser" / "assemble.py")
assemble = importlib.util.module_from_spec(SPEC)
SPEC.loader.exec_module(assemble)


class AssembleTrial(unittest.TestCase):
    def setUp(self) -> None:
        folder = tempfile.TemporaryDirectory()
        self.addCleanup(folder.cleanup)
        self.root = Path(folder.name)
        self.write_program(b"\0asm one")

    def write_program(self, wasm: bytes) -> None:
        (self.root / "program.js").write_bytes(b"script")
        (self.root / "program.wasm").write_bytes(wasm)
        (self.root / "qtloader.js").write_bytes(b"loader")

    def make(self) -> tuple[dict[str, str], Path]:
        out = self.root / "trial"
        return assemble.assemble(self.root / "program", out), out

    def test_every_file_that_the_page_names_is_there(self) -> None:
        _, out = self.make()
        page = (out / "index.html").read_text(encoding="utf-8")
        script = (out / "trial.js").read_text(encoding="utf-8")
        named = re.findall(r'(?:src|href)="([\w.-]+?)(?:\?[^"]*)?"', page)
        named += re.findall(r'(?:download|addScript)\("([^"]+)"\)', script)
        self.assertGreaterEqual(len(named), 6)
        for name in named:
            self.assertTrue((out / name).is_file(), name)
        self.assertNotIn("@", re.sub(r"@media", "", page))

    def test_the_program_unpacks_to_what_was_built(self) -> None:
        values, out = self.make()
        packed = (out / "field-test.wasm.gz").read_bytes()
        self.assertEqual(gzip.decompress(packed), b"\0asm one")
        self.assertEqual(values["@WASM_BYTES@"], str(len(packed)))

    def test_the_mark_changes_with_the_program_only(self) -> None:
        first, _ = self.make()
        self.assertEqual(self.make()[0], first)
        self.write_program(b"\0asm two")
        self.assertNotEqual(self.make()[0]["@BUILD@"], first["@BUILD@"])

    def test_an_old_file_does_not_stay(self) -> None:
        _, out = self.make()
        (out / "old.js").write_text("old", encoding="utf-8")
        self.make()
        self.assertFalse((out / "old.js").exists())


if __name__ == "__main__":
    unittest.main()

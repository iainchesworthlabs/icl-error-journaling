# SPDX-License-Identifier: GPL-3.0-or-later
"""Tests that a site update and an application release stay apart (label: unit).

The two used one GitHub environment, so a site update replaced the state of the last application release, and a final version was
published on GitHub before it was on the App Store (docs/ci.md, "Publishing the site"; docs/releasing.md).

Run with: python3 -m unittest discover -s tools/tests -v
"""

from __future__ import annotations

import json
import re
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
WORKFLOWS = ROOT / ".github" / "workflows"
STAGE = (WORKFLOWS / "docs-stage.yml").read_text(encoding="utf-8")
RELEASE = (WORKFLOWS / "release.yml").read_text(encoding="utf-8")
ENVIRONMENTS = json.loads((ROOT / ".github" / "repo-settings.json").read_text(encoding="utf-8"))["environments"]


class ReleaseEnvironments(unittest.TestCase):
    def test_the_site_has_its_own_environment(self) -> None:
        self.assertEqual(re.findall(r"environment:\n\s+name: (\S+)", STAGE), ["site"])

    def test_only_an_application_release_waits_for_a_reviewer(self) -> None:
        self.assertTrue(ENVIRONMENTS["release"]["reviewers"])
        self.assertEqual(ENVIRONMENTS["site"]["reviewers"], [])

    def test_a_final_release_is_a_draft(self) -> None:
        self.assertIn("draft: ${{ !contains(github.ref_name, '-') }}", RELEASE)


if __name__ == "__main__":
    unittest.main()

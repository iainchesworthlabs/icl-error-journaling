# SPDX-License-Identifier: GPL-3.0-or-later
"""Tests for tools/ci/find_testflight_builds.py, and for the parts of release.yml that it depends on (label: unit).

Run with: python3 -m unittest discover -s tools/tests -v
"""

from __future__ import annotations

import sys
import unittest
from pathlib import Path
from typing import Any

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools" / "ci"))

import find_testflight_builds as finder  # noqa: E402

COMMIT = "a" * 40


def run(run_id: int, number: int, commit: str = COMMIT) -> dict[str, Any]:
    return {"id": run_id, "run_number": number, "head_sha": commit}


def job(platform: str, conclusion: str | None) -> dict[str, Any]:
    return {"name": finder.JOBS[platform], "steps": [{"name": finder.RECORD_STEP, "conclusion": conclusion}]}


def find(runs: list[dict[str, Any]], jobs: dict[int, list[dict[str, Any]]], this_run: str = "99") -> dict[str, str]:
    def get(path: str) -> dict[str, Any]:
        if "/workflows/" in path:
            return {"workflow_runs": runs}
        return {"jobs": jobs[int(path.split("/runs/")[1].split("/")[0])]}

    return finder.find_builds("owner/repo", COMMIT, this_run, get)


class FindBuildsTest(unittest.TestCase):
    def test_no_earlier_run(self) -> None:
        self.assertEqual(find([run(99, 30)], {}), {"ios": "", "mac": ""})

    def test_both_platforms_of_a_manual_upload(self) -> None:
        self.assertEqual(find([run(99, 30), run(1, 29)], {1: [job("ios", "success"), job("mac", "success")]}),
                         {"ios": "29", "mac": "29"})

    def test_a_run_that_only_validated_does_not_count(self) -> None:
        self.assertEqual(find([run(1, 29)], {1: [job("ios", "skipped"), job("mac", "skipped")]}), {"ios": "", "mac": ""})

    def test_one_platform_can_be_missing(self) -> None:
        self.assertEqual(find([run(1, 29)], {1: [job("ios", "success"), job("mac", None)]}), {"ios": "29", "mac": ""})

    def test_the_newest_upload_of_each_platform_wins(self) -> None:
        jobs = {1: [job("ios", "success"), job("mac", "success")], 2: [job("ios", "success"), job("mac", "skipped")]}
        self.assertEqual(find([run(1, 28), run(2, 29)], jobs), {"ios": "29", "mac": "28"})

    def test_an_earlier_attempt_counts(self) -> None:
        self.assertEqual(find([run(1, 29)], {1: [job("ios", "success"), job("ios", "failure")]}), {"ios": "29", "mac": ""})

    def test_a_different_commit_does_not_count(self) -> None:
        self.assertEqual(find([run(1, 29, "b" * 40)], {1: [job("ios", "success")]}), {"ios": "", "mac": ""})


class WorkflowTest(unittest.TestCase):
    """A changed name in release.yml would make every tag upload again, with no error."""

    def test_the_workflow_has_the_names(self) -> None:
        workflow = (ROOT / ".github" / "workflows" / finder.WORKFLOW).read_text(encoding="utf-8")
        for name in finder.JOBS.values():
            self.assertEqual(workflow.count(f"    name: {name}\n"), 1, name)
        self.assertEqual(workflow.count(f"      - name: {finder.RECORD_STEP}\n"), len(finder.JOBS))
        for platform in finder.JOBS:
            self.assertIn(f"needs.version.outputs.{platform}-build == ''", workflow)


if __name__ == "__main__":
    unittest.main()

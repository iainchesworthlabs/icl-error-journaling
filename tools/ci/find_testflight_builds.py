#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
"""Find the TestFlight builds that earlier Release runs already uploaded from a commit.

    python3 tools/ci/find_testflight_builds.py <commit>

A Release run uploads with its run number as the build number, so a tag on a commit that a manual run uploaded would
send the same code to Apple again under a different number. This prints `ios=<number>` and `mac=<number>` for the
newest upload of each platform, empty when there is none, in the form that GITHUB_OUTPUT takes.

An upload counts when the step RECORD_STEP of the platform's job succeeded. release.yml runs that step only after an
upload that a release can use. The script reads the repository from GITHUB_REPOSITORY and the current run from
GITHUB_RUN_ID, which it leaves out. It needs `gh` with `actions: read`, and fails when GitHub does not answer: a release
must stop then, not upload a second time.
"""

from __future__ import annotations

import json
import os
import subprocess
import sys
from collections.abc import Callable
from typing import Any

WORKFLOW = "release.yml"
JOBS = {"ios": "Package (iOS)", "mac": "Package (Mac)"}
RECORD_STEP = "Record the TestFlight build"


def github(path: str) -> dict[str, Any]:
    result = subprocess.run(["gh", "api", path], check=True, stdout=subprocess.PIPE, text=True)
    return json.loads(result.stdout)


def find_builds(repo: str, commit: str, this_run: str, get: Callable[[str], dict[str, Any]] = github) -> dict[str, str]:
    builds = dict.fromkeys(JOBS, "")
    runs = get(f"repos/{repo}/actions/workflows/{WORKFLOW}/runs?head_sha={commit}&per_page=100")["workflow_runs"]
    for run in sorted(runs, key=lambda item: item["run_number"], reverse=True):
        if run["head_sha"] != commit or str(run["id"]) == this_run:
            continue
        # `all` keeps the jobs of an earlier attempt: a build that it uploaded is still in TestFlight.
        jobs = get(f"repos/{repo}/actions/runs/{run['id']}/jobs?filter=all&per_page=100")["jobs"]
        for platform, name in JOBS.items():
            uploaded = any(
                step["name"] == RECORD_STEP and step["conclusion"] == "success"
                for job in jobs
                if job["name"] == name
                for step in job.get("steps", [])
            )
            if uploaded and not builds[platform]:
                builds[platform] = str(run["run_number"])
        if all(builds.values()):
            break
    return builds


def main(argv: list[str]) -> int:
    if len(argv) != 2:
        print("usage: find_testflight_builds.py <commit>", file=sys.stderr)
        return 2
    builds = find_builds(os.environ["GITHUB_REPOSITORY"], argv[1], os.environ.get("GITHUB_RUN_ID", ""))
    for platform, number in builds.items():
        print(f"{platform}={number}")
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))

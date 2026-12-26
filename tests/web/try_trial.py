#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
"""Start the trial in real browsers and log an error in it (docs/testing.md, "The trial in a browser").

    python3 tests/web/try_trial.py --trial build/web-release/trial [--browser chromium] [--pictures <folder>]

The folder is served as the site serves it: under app/, with a page beside it that shows it in a frame. The application draws on
a canvas, so the test taps at places of the Log screen and looks at the result: the picture of the tile changes, and in Chromium,
where a page may read the clipboard, the copied log contains the error.

It needs the package of requirements/web-test.txt and its browsers (`playwright install`). CHROMIUM names another Chromium.
"""

from __future__ import annotations

import argparse
import functools
import http.server
import os
import shutil
import sys
import tempfile
import threading
import time
from pathlib import Path

from playwright.sync_api import Browser, Error, Frame, Page, Playwright, sync_playwright

BROWSERS = ("chromium", "firefox", "webkit")
# The size of the frame on the site's page, and places in it, in CSS pixels.
WIDTH, HEIGHT = 402, 874
FIRST_TILE = (74, 400)
FIRST_TILE_COUNT = {"x": 90, "y": 345, "width": 50, "height": 45}
LAST_TAB_ROW_FROM_BOTTOM = 28
REVIEW_TAB_X = 151
COPY_LOG = (355, 22)
START_LIMIT_S = 60
FRAME_PAGE = f"""<!doctype html><title>try</title><style>body {{ margin: 0 }}</style>
<iframe src="../app/" width="{WIDTH}" height="{HEIGHT}" style="border: 0"></iframe>"""


class QuietHandler(http.server.SimpleHTTPRequestHandler):
    def log_message(self, *_args: object) -> None:
        pass


def serve(site: Path) -> http.server.ThreadingHTTPServer:
    server = http.server.ThreadingHTTPServer(("127.0.0.1", 0), functools.partial(QuietHandler, directory=str(site)))
    threading.Thread(target=server.serve_forever, daemon=True).start()
    return server


def launch(playwright: Playwright, name: str) -> Browser:
    if name == "chromium":
        # A runner has no graphics card: SwiftShader draws WebGL.
        return playwright.chromium.launch(executable_path=os.environ.get("CHROMIUM"),
                                          args=["--use-gl=angle", "--use-angle=swiftshader", "--enable-unsafe-swiftshader"])
    if name == "firefox":
        # With a display, Firefox gets its WebGL from Mesa. Without one it can have none.
        return playwright.firefox.launch(headless="DISPLAY" not in os.environ, firefox_user_prefs={"webgl.force-enabled": True})
    return playwright.webkit.launch()


def describe(browser: Browser) -> str:
    """What the browser says about itself in a frame, for the log of a failed test."""
    said = []
    for touch in (False, True):
        said += describe_page(browser.new_page(viewport={"width": 900, "height": 900}, has_touch=touch))
    return f"version {browser.version}, page and frame, without and with touch: {said}"


def describe_page(page: Page) -> list[dict[str, object]]:
    page.set_content("<iframe srcdoc='<p>frame</p>'></iframe>")
    asked = """() => {
        const gl = document.createElement("canvas").getContext("webgl2");
        return {
            screen: [screen.width, screen.height],
            coarse: matchMedia("(pointer: coarse)").matches,
            touch: "ontouchstart" in window,
            webgl: gl && String(gl.getParameter(gl.RENDERER)),
        };
    }"""
    said = [frame.evaluate(asked) for frame in page.frames]
    page.close()
    return said


def wait_until_started(view: Page | Frame) -> float:
    """Wait until the start picture has gone; the seconds that it took."""
    begin = time.monotonic()
    view.wait_for_function("document.getElementById('front').hidden", timeout=START_LIMIT_S * 1000)
    return time.monotonic() - begin


def wait_for_change(page: Page, clip: dict[str, int], before: bytes, seconds: float = 10) -> bool:
    end = time.monotonic() + seconds
    while time.monotonic() < end:
        if page.screenshot(clip=clip) != before:
            return True
        page.wait_for_timeout(200)
    return False


def settle(page: Page, clip: dict[str, int], seconds: float = 20) -> bytes:
    """The picture of `clip` when it has been the same for a second."""
    end = time.monotonic() + seconds
    last = page.screenshot(clip=clip)
    same_since = time.monotonic()
    while time.monotonic() < end:
        page.wait_for_timeout(250)
        now = page.screenshot(clip=clip)
        if now != last:
            last, same_since = now, time.monotonic()
        elif time.monotonic() - same_since > 1:
            break
    return last


def check_in_frame(browser: Browser, name: str, address: str, pictures: Path | None) -> list[str]:
    """The page of the site on a computer: nothing loads before Start, and an error can be logged."""
    problems: list[str] = []
    context = browser.new_context(viewport={"width": 900, "height": 900})
    if name == "chromium":
        context.grant_permissions(["clipboard-read", "clipboard-write"])
    page = context.new_page()
    asked: list[str] = []
    page.on("request", lambda request: asked.append(request.url))
    page.on("pageerror", lambda error: problems.append(f"an error on the page: {error}"))
    page.on("crash", lambda _page: print(f"{name}: the page crashed", file=sys.stderr))
    page.on("console", lambda message: print(f"{name}: {message.type}: {message.text}") if message.type == "error" else None)
    page.on("framenavigated", lambda moved: print(f"{name}: opened {moved.url}"))
    page.goto(address + "try/")
    frame = page.frames[1]
    frame.wait_for_selector("#start")
    page.wait_for_load_state("networkidle")
    if any(".wasm" in url or "field-test.js" in url for url in asked):
        problems.append("the program was downloaded before Start")
    frame.click("#start")
    seconds = wait_until_started(frame)
    everything = {"x": 0, "y": 0, "width": WIDTH, "height": HEIGHT}
    settle(page, everything)
    print(f"{name}: started after {seconds:.1f} s")
    if any(not url.startswith(address) and not url.startswith(("blob:", "data:")) for url in asked):
        problems.append(f"something was loaded from another host: {asked}")

    before = page.screenshot(clip=FIRST_TILE_COUNT)
    page.mouse.dblclick(*FIRST_TILE)
    if not wait_for_change(page, FIRST_TILE_COUNT, before):
        problems.append("a double-click on the first tile did not change its count")
    if name == "chromium":
        page.mouse.click(REVIEW_TAB_X, HEIGHT - LAST_TAB_ROW_FROM_BOTTOM)
        settle(page, everything)
        page.mouse.click(*COPY_LOG)
        page.wait_for_timeout(1000)
        copied = page.evaluate("navigator.clipboard.readText()")
        if "Wrong Response" not in copied or "Sam Example" not in copied:
            problems.append(f"the copied log is not the log of the sample setup: {copied!r}")
    if pictures:
        page.screenshot(path=pictures / f"{name}-frame.png")
    context.close()
    return problems


def check_on_phone(browser: Browser, name: str, address: str, pictures: Path | None) -> list[str]:
    """On a phone, Start leaves the site's page and the application fills the screen under the notice."""
    problems: list[str] = []
    options = {"viewport": {"width": 390, "height": 760}, "screen": {"width": 390, "height": 844}, "has_touch": True}
    if name != "firefox":
        options["is_mobile"] = True
    context = browser.new_context(**options)
    page = context.new_page()
    page.goto(address + "try/")
    page.frames[1].click("#start")
    page.wait_for_url("**/app/#start")
    wait_until_started(page)
    settle(page, {"x": 0, "y": 0, "width": 390, "height": 760})
    if not page.locator("#bar").is_visible():
        problems.append("the notice about the entries does not show on a phone")
    if pictures:
        page.screenshot(path=pictures / f"{name}-phone.png")
    context.close()
    return problems


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--trial", type=Path, required=True, help="the folder that packaging/browser/assemble.py made")
    parser.add_argument("--browser", action="append", choices=BROWSERS, help="only this one; the default is all three")
    parser.add_argument("--pictures", type=Path, help="keep a picture of each page here")
    args = parser.parse_args()
    if args.pictures:
        args.pictures.mkdir(parents=True, exist_ok=True)

    failed = False
    with tempfile.TemporaryDirectory() as folder, sync_playwright() as playwright:
        site = Path(folder)
        shutil.copytree(args.trial, site / "app")
        (site / "try").mkdir()
        (site / "try" / "index.html").write_text(FRAME_PAGE, encoding="utf-8")
        server = serve(site)
        address = f"http://127.0.0.1:{server.server_port}/"
        for name in args.browser or BROWSERS:
            browser = launch(playwright, name)
            print(f"{name}: {describe(browser)}", flush=True)
            for check in (check_in_frame, check_on_phone):
                try:
                    problems = check(browser, name, address, args.pictures)
                except Error as error:
                    problems = [str(error)]
                for problem in problems:
                    failed = True
                    print(f"{name}: {check.__name__}: {problem}", file=sys.stderr)
            browser.close()
        server.shutdown()
    print("trial: failed" if failed else "trial: ok")
    return 1 if failed else 0


if __name__ == "__main__":
    raise SystemExit(main())

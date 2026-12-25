#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
"""Fail when the application's own code could use the network.

    python3 tools/ci/check_no_network.py [--root .]

The store answers ("Data Not Collected", Play's "no data collected or shared") and the privacy policy say that the
application never connects to anything. Qt QML links Qt Network into the iOS executable all the same (the kit is built
with qml_network, so a QML item could load a remote URL), and packaging/ios/verify_app.sh reports that code. This check
covers the other half: the application's own sources in apps/ and libs/ (tests and test rigs aside) must not

(The one exception is libs/profiling: Tracy's profiler listens on the local network when a person turns it on, or in a
TestFlight or Debug build. docs/profiling.md and the privacy policy say what it sends. It may use a network API, but it
may not name a remote URL.)

  * use a network API: Qt Network classes or headers, NSURLSession or NSURLConnection, CFNetwork, Network.framework, BSD
    sockets or the resolver;
  * link Qt6::Network or ask find_package for Network;
  * name a remote URL (http, https, ftp, ws or wss), other than the project's own pages on GitHub and its documentation
    site. Those only ever open in the browser, outside the application, through Qt.openUrlExternally;
  * show a value in a QML Text that sets no textFormat. The default, Text.AutoText, reads a value that looks like markup
    as markup, and an <img> in it makes Qt Quick fetch the address. A name from a setup file or a note is such a value.
    A Text whose text is one literal, with or without qsTr(), needs no textFormat.
"""

from __future__ import annotations

import argparse
import re
import sys
from pathlib import Path

import qml_source

ROOT = Path(__file__).resolve().parents[2]
SOURCE_DIRS = ("apps", "libs")
SUFFIXES = {".cpp", ".hpp", ".h", ".mm", ".m", ".qml", ".js", ".txt", ".cmake", ".plist", ".in"}
SKIPPED_PARTS = {"tests", "test", "rig"}
# The profiler: the only code that may use a network API.
PROFILER = "libs/profiling/"
ALLOWED_URL = re.compile(
    r"^https://(github\.com/iainchesworthlabs/|iainchesworthlabs\.com/field-test/|www\.gnu\.org/licenses/)"
)
URL = re.compile(r"\b(?:https?|ftp|wss?)://[^\s\"'<>)]+", re.IGNORECASE)
# Property list and XML namespaces name a URL that nothing ever fetches.
SCHEMA_URL = re.compile(
    r"^http://www\.apple\.com/DTDs/|^http://www\.w3\.org/|^http://www\.freedesktop\.org/standards/shared-mime-info$"
)
NETWORK_APIS = re.compile(
    r"\b(QNetwork\w+|QTcpSocket|QTcpServer|QUdpSocket|QSslSocket|QSslConfiguration|QWebSocket\w*|QHostInfo|QHostAddress|"
    r"QDnsLookup|QLocalSocket|QLocalServer|QtNetwork|NSURLSession\w*|NSURLConnection|CFNetwork|CFSocket\w*|"
    r"CFStreamCreatePairWithSocket\w*|nw_connection_\w+|nw_listener_\w+|getaddrinfo|gethostbyname)\b"
    r"|#\s*(?:include|import)\s*[<\"](?:sys/socket\.h|netinet/|arpa/inet\.h|netdb\.h|Network/|CFNetwork/)"
)
CMAKE_NETWORK = re.compile(r"Qt6?::Network\b|find_package\s*\([^)]*\bNetwork\b", re.IGNORECASE)

TEXT_ITEM = re.compile(r"\bText\s*\{")
LITERAL_TEXT = re.compile(r"\s*(?:qsTr\(\s*)?\"[^\"]*\"\s*\)?\s*(?:[;\n}]|$)")


def own_properties(code: str, start: int) -> str:
    """The body of the block whose content starts at `start`, with everything inside a nested brace replaced by spaces."""
    out = []
    depth = 0
    for char in code[start:]:
        if char == "}":
            if depth == 0:
                break
            depth -= 1
        out.append(char if depth == 0 or char == "\n" else " ")
        if char == "{":
            depth += 1
    return "".join(out)


def check_text_formats(rel: str, text: str) -> list[str]:
    """A Text that shows a value and leaves the format to Qt."""
    source = qml_source.blank_comments(text)
    code = qml_source.blank_strings(source)  # the same length, so an index in one is an index in the other
    problems = []
    for match in TEXT_ITEM.finditer(code):
        body = own_properties(code, match.end())
        if re.search(r"\btextFormat\s*:", body):
            continue
        shown = re.search(r"(?:^|[;\s])text\s*:", body)
        if shown and LITERAL_TEXT.match(source, match.end() + shown.end()):
            continue
        problems.append(f"{rel}:{qml_source.line_of(code, match.start())}: a Text shows a value and sets no textFormat; "
                        "use Text.PlainText, or markup in the value could load a remote image")
    return problems


def sources(root: Path) -> list[Path]:
    found = []
    for directory in SOURCE_DIRS:
        base = root / directory
        if not base.is_dir():
            continue
        for path in sorted(base.rglob("*")):
            if not path.is_file() or path.suffix.lower() not in SUFFIXES:
                continue
            if SKIPPED_PARTS & set(path.relative_to(root).parts):
                continue
            found.append(path)
    return found


def check_text(rel: str, text: str) -> list[str]:
    problems = []
    may_use_network = rel.startswith(PROFILER)
    is_cmake = rel.endswith((".txt", ".cmake"))
    for number, line in enumerate(text.splitlines(), 1):
        if is_cmake:
            if not may_use_network and CMAKE_NETWORK.search(line.split("#", 1)[0]):
                problems.append(f"{rel}:{number}: links Qt Network; the application has no network access")
        elif not may_use_network:
            match = NETWORK_APIS.search(line)
            if match:
                problems.append(f"{rel}:{number}: uses a network API ({match.group(0).strip()})")
        for url in URL.findall(line):
            if not (ALLOWED_URL.match(url) or SCHEMA_URL.match(url)):
                problems.append(f"{rel}:{number}: names a remote URL ({url}); only the project's own pages may appear")
    return problems


def check(root: Path) -> list[str]:
    problems = []
    for path in sources(root):
        rel = path.relative_to(root).as_posix()
        text = path.read_text(encoding="utf-8", errors="replace")
        problems += check_text(rel, text)
        if path.suffix.lower() == ".qml":
            problems += check_text_formats(rel, text)
    return problems


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--root", type=Path, default=ROOT)
    args = parser.parse_args(argv)
    problems = check(args.root)
    for problem in problems:
        print(f"::error::{problem}")
    if problems:
        return 1
    print("No network use outside libs/profiling: ok")
    return 0


if __name__ == "__main__":
    sys.exit(main())

#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-3.0-or-later
# Sign a Mac application from the inside out.
#
#   apps/app/packaging/macos/sign_app.sh <name.app> <identity | -> <entitlements>
#
# Every library and framework gets a signature of its own and no entitlements; only the program gets the entitlements.
# `codesign --deep` would give them to all, and Apple asks not to use it for signing.
set -euo pipefail

[ $# -eq 3 ] || { echo "usage: sign_app.sh <app> <identity | -> <entitlements>" >&2; exit 2; }
app="$1"
identity="$2"
entitlements="$3"

flags=(--force --sign "$identity")
# A certificate's signature carries a timestamp from Apple. An ad-hoc one cannot.
if [ "$identity" = "-" ]; then flags+=(--timestamp=none); else flags+=(--timestamp); fi

find "$app/Contents" -type f -name '*.dylib' -not -path '*.framework/*' -print0 | while IFS= read -r -d '' library; do
  codesign "${flags[@]}" "$library"
done
find "$app/Contents/Frameworks" -maxdepth 1 -type d -name '*.framework' -print0 | while IFS= read -r -d '' framework; do
  codesign "${flags[@]}" "$framework"
done
codesign "${flags[@]}" --entitlements "$entitlements" "$app"
codesign --verify --deep --strict "$app"

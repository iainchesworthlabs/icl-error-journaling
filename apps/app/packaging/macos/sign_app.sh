#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-3.0-or-later
# Sign a Mac application from the inside out.
#
#   apps/app/packaging/macos/sign_app.sh <name.app> <identity | -> <entitlements> [provisioning profile]
#
# Every library and framework gets a signature of its own and no entitlements; only the program gets the entitlements.
# `codesign --deep` would give them to all, and Apple asks not to use it for signing.
#
# TestFlight takes only an application that carries its provisioning profile and names, in its entitlements, the identifier
# and the team of that profile. With a profile, both are added here; field-test.entitlements stays what the application may do.
set -euo pipefail

[ $# -eq 3 ] || [ $# -eq 4 ] || { echo "usage: sign_app.sh <app> <identity | -> <entitlements> [profile]" >&2; exit 2; }
app="$1"
identity="$2"
entitlements="$3"
profile="${4:-}"

if [ -n "$profile" ]; then
  work="$(mktemp -d)"
  trap 'rm -rf "$work"' EXIT
  security cms -D -i "$profile" > "$work/profile.plist"
  cp "$entitlements" "$work/entitlements.plist"
  for name in com.apple.application-identifier com.apple.developer.team-identifier; do
    value="$(/usr/libexec/PlistBuddy -c "Print :Entitlements:$name" "$work/profile.plist")"
    /usr/libexec/PlistBuddy -c "Add :$name string $value" "$work/entitlements.plist"
  done
  entitlements="$work/entitlements.plist"
  cp "$profile" "$app/Contents/embedded.provisionprofile"
  chmod 644 "$app/Contents/embedded.provisionprofile"
  # Apple refuses a file that carries the mark of a download.
  xattr -cr "$app"
fi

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

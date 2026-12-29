#!/usr/bin/env bash
# First look: which permissions and screen the runner has, and what the app shows.
set -uo pipefail
app="$1"; d="$RUNNER_TEMP/drive"; out="$RUNNER_TEMP/out"; mkdir -p "$out"
swiftc -O -o "$d" tools/mac/drive.swift || exit 1
"$d" trusted; sw_vers; system_profiler SPDisplaysDataType | tail -15
show() { sips -s format jpeg -s formatOptions 45 -Z 1100 "$1" --out "$out/s.jpg" > /dev/null; echo "PICTURE $2 $(base64 < "$out/s.jpg" | tr -d '\n')"; }
shot() { sleep 1; screencapture -x "$out/$1.png" && show "$out/$1.png" "$1"; }
"$d" modes; for m in "1920 1200 2" "1680 1050 2" "1440 900 2" "1920 1200 1" "1920 1080 1" "1600 1200 1" "1680 1050 1" "1440 900 1"; do r=$("$d" mode $m); echo "$m $r"; [[ "$r" == mode:* ]] && break; done
defaults write com.apple.dock autohide -bool true; killall Dock; sleep 2; "$d" trusted
cp tools/mac/demo-setup.json "$RUNNER_TEMP/demo-setup.ejconfig"
open "$app"; sleep 7; "$d" enhance; sleep 1; "$d" size 60 60 1280 800; "$d" tree | head -40
open -a "$app" "$RUNNER_TEMP/demo-setup.ejconfig"; sleep 4; shot import; "$d" tree | head -60

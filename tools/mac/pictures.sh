#!/usr/bin/env bash
# First look: which permissions and screen the runner has, and what the app shows.
set -uo pipefail
app="$1"; d="$RUNNER_TEMP/drive"; out="$RUNNER_TEMP/out"; mkdir -p "$out"
swiftc -O -o "$d" tools/mac/drive.swift || exit 1
"$d" trusted; sw_vers; system_profiler SPDisplaysDataType | tail -15
show() { sips -s format jpeg -s formatOptions 45 -Z 1100 "$1" --out "$out/s.jpg" > /dev/null; echo "PICTURE $2 $(base64 < "$out/s.jpg" | tr -d '\n')"; }
shot() { sleep 1; screencapture -x "$out/$1.png" && show "$out/$1.png" "$1"; }
clang -fobjc-arc -framework AppKit -o "$RUNNER_TEMP/display" tools/mac/display.m && { "$RUNNER_TEMP/display" & } ; sleep 4; "$d" trusted
S=$("$d" trusted | sed 's/.*scale: \([0-9]*\).*/\1/'); [ "$S" = 1 ] && "$d" mode 1920 1080 1
defaults write com.apple.dock autohide -bool true; killall Dock; sleep 2
cp tools/mac/demo-setup.json "$RUNNER_TEMP/demo-setup.ejconfig"
win() { screencapture -x -o -l"$("$d" window)" "$out/$1.png"; }
pic() { sleep 1.2; win "$1"; show "$out/$1.png" "$1"; }
say() { echo "== $*"; }
on() { sleep 0.7; win now; "$d" find "$out/now.png" "$("$d" bounds)" "$S" "$@"; }
words() { sleep 1; win now; "$d" text "$out/now.png"; }
say start; open "$app"; sleep 6; for i in 1 2; do "$d" size 60 60 1440 900; done; "$d" tree | head -40
say import; open -a "$app" "$RUNNER_TEMP/demo-setup.ejconfig"; sleep 3; on "Use this setup"; sleep 2; pic 01-after-import; words
say one click only gives a hint; on "Wrong Response"; pic 02-one-click
say double-click logs; on "Wrong Response" 2; sleep 1; pic 03-first; words
say a note by keyboard; "$d" key 45 cmd; sleep 0.5; "$d" type "Room 2 is ready"; "$d" key 36; pic 04-note
for t in "Audio Dropout" "Timed Out" "Slow Response" "Audio Dropout"; do on "$t" 2; sleep 1; done; pic 05-log
say undo; "$d" key 6 cmd; pic 06-undo
say menu of an entry; on "Room 2 is ready" 1 right; sleep 1; pic 07-menu; words | tail -12; "$d" key 53
for n in 18 19 20 21 23; do say "tab key $n"; "$d" key $n cmd; pic "10-tab-$n"; done
say settings; "$d" key 43 cmd; pic 11-settings
"$d" key 18 cmd; say share; "$d" key 1 cmd shift; sleep 1; pic 12-share; screencapture -x "$out/desk.png"; show "$out/desk.png" 13-desk
"$d" key 53
say quit and start again; "$d" key 12 cmd; sleep 3; pgrep -fl field-test || echo "the app has closed"
open "$app"; sleep 6; "$d" bounds; pic 14-again; words
ls ~/Library/Containers/com.iainchesworthlabs.fieldtest/Data 2>&1 | head; ls ~/Library/Logs/DiagnosticReports 2>/dev/null
log show --last 4m --predicate 'process == "field-test" OR (eventMessage CONTAINS "field-test" AND eventMessage CONTAINS "deny")' --style compact 2>/dev/null | grep -i "deny\|error\|fault" | cut -c1-220 | tail -15
kill %1

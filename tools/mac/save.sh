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
desk() { sleep 0.7; screencapture -x "$out/desk.png"; }
ondesk() { desk; "$d" find "$out/desk.png" 0,0 "$S" "$@"; }
clock() { sudo date "$1" > /dev/null; }
full() { sleep 1.5; win "$1"; base64 < "$out/$1.png" | tr -d '\n' | fold -w 6000 | sed "s/^/FULL $1 /"; echo; }
at() { local w; w=$("$d" window); "$d" click "$((60 + $1))" "$((60 + $2))"; }
logs() { local t; for t in "$@"; do clock "$D${t%% *}"; on "${t#* }" 2; done; }
details() { "$d" key 18 cmd; on "Sam Example"; sleep 0.6; [ "$1" = - ] || { on "UNIT-"; "$d" type "$1"; on "$2"; on "1.4.2"; "$d" type "$3"; "$d" scroll 700 500 -40; sleep 0.5; on "a1b2c3d"; "$d" type "$4"; }; }

open "$app"; sleep 5; for i in 1 2; do "$d" size 60 60 1440 900; done
open -a "$app" "$RUNNER_TEMP/demo-setup.ejconfig"; sleep 2; on "Use this setup"; sleep 1.5; at 794 188
on "Audio Dropout" 2; sleep 6
say save; "$d" key 1 cmd shift; sleep 2; on "Save as a text file"; sleep 2.5; "$d" key 36; pic 01-saved; words | grep -i "saved\|shared\|could\|again"
"$d" key 19 cmd; pic 02-review
say export; osascript -e 'tell application "System Events" to tell process "Field Test" to click menu item "Export Setup…" of menu "File" of menu bar 1'; sleep 2; desk; show "$out/desk.png" 03-export; "$d" key 36; sleep 2.5; desk; show "$out/desk.png" 04-exported
say files; find ~ -newer "$RUNNER_TEMP/demo-setup.ejconfig" \( -name "field-test*" -o -name "*.ejconfig*" -o -name "*.txt" \) -not -path "*/Library/Caches/*" 2>/dev/null | head -20; ls -la ~/Documents
log show --last 2m --predicate 'eventMessage CONTAINS "deny" AND eventMessage CONTAINS "ield"' --style compact 2>/dev/null | cut -c1-260 | sort -u -k6 | head -40
kill %1

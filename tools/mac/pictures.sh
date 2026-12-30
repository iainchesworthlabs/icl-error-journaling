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
sudo systemsetup -setusingnetworktime off > /dev/null 2>&1; sudo systemsetup -settimezone Africa/Nairobi > /dev/null 2>&1; date
T0=$SECONDS; U0=$(date +%s)
D=1224; clock 12240905
open "$app"; sleep 5; for i in 1 2; do "$d" size 60 60 1440 900; done
open -a "$app" "$RUNNER_TEMP/demo-setup.ejconfig"; sleep 2; on "Use this setup"; sleep 1.5; at 794 188
newday() { osascript -e 'tell application "Finder" to activate'; sleep 2; open "$app"; sleep 3; }
say day 1; details 12 "North Site" 1.4.1 9f8e7d6; pic 01-details; words | tail -12; on "Start logging"
logs "0931 Timed Out" "1010 Slow Response" "1344 Timed Out"
say open the save window and cancel it; "$d" key 1 cmd shift; sleep 2; for k in 1 2 3 4 5; do on "Save as a text" && break; done; sleep 2.5; "$d" key 53; sleep 1.5; pic 01b-cancelled
say day 2; D=1228; clock 12280858; newday; pic 02-newday; words | grep -i "share\|start\|keep"
{ for k in 1 2 3 4 5 6; do on "Start a new log" && break; sleep 1; done; }; sleep 1; details 27 "South Site" 1.4.2 a1b2c3d; on "Start logging"
logs "0915 Audio Dropout" "0948 Wrong Response" "1105 Lost Connection" "1420 Audio Dropout"
say undo with the key; "$d" key 6 cmd; pic 03-undo; words | grep -i entr
say save as a text file; "$d" key 1 cmd shift; sleep 2; for k in 1 2 3 4 5; do on "Save as a text" && break; done; sleep 2.5; desk; show "$out/desk.png" 04-save; "$d" key 36; sleep 2
pic 04b-saved; for f in ~/Documents ~/Desktop ~/Library/Containers/com.iainchesworthlabs.fieldtest/Data/Documents; do echo "$f:"; ls -la "$f" 2>&1 | tail -4; done; cat ~/Documents/field-test-* 2>&1
say day 3; D=1229; clock 12290902; newday; pic 04c-newday
on "Start a new log"; sleep 1; details 27 "North Site" 1.4.2 a1b2c3d; on "Start logging"
logs "0914 Wrong Response" "0941 Audio Dropout"
"$d" key 45 cmd; sleep 0.4; "$d" type "Restarted the unit"; on "Restarted the unit"; clock 12290943; at 775 123
"$d" key 19 cmd; logs "1005 Start task" "1010 Entered room 1"; "$d" key 18 cmd
logs "1022 Slow Response" "1047 Lost Connection" "1115 Audio Dropout" "1138 Sequence Out" "1206 Step Skipped"
"$d" key 19 cmd; logs "1210 End task"; sleep 8; full 2-observations; "$d" key 18 cmd; full 1-log; "$d" key 20 cmd; full 3-review
"$d" key 21 cmd; full 4-history; "$d" key 23 cmd; full 5-settings; "$d" key 18 cmd
on "Restarted the unit" 1 right; pic 05-menu; "$d" key 53; sleep 0.5
osascript -e 'tell application "System Events" to tell appearance preferences to set dark mode to true'; sleep 1; full 6-log-dark
say VoiceOver; open -a VoiceOver; sleep 4; "$d" at 160 560; "$d" at 1000 200; "$d" at 460 150; "$d" tree | head -40; osascript -e 'tell application "System Events" to tell process "Field Test" to get entire contents of window 1' 2>&1 | cut -c1-600; pkill -x VoiceOver
sudo date -r $((U0 + SECONDS - T0)) +%m%d%H%M | xargs sudo date > /dev/null
kill %1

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
panel() { "$d" key 1 cmd shift; sleep 1.5; for k in 1 2 3 4 5; do on "$1" && break; done; sleep 2.5; }
ask() { say "$1: the question of the next day"; words | grep -i "log\|shared"; pic "$2"; }
say cancel; panel "Save as a text"; "$d" key 53; sleep 1.5; D=1225; clock 12250858; newday; ask "after a cancelled save, must offer Share first" c1
"$d" press "Start a new log"; sleep 1.5; logs "0915 Audio Dropout"
say save; panel "Save as a text"; "$d" key 36; sleep 2; ls ~/Documents; D=1226; clock 12260858; newday; ask "after a save, no Share first" c2
"$d" press "Start a new log"; sleep 1.5; logs "0915 Audio Dropout"
say copy; panel "Copy the text"; pbpaste | tail -2; D=1227; clock 12270858; newday; ask "after a copy, no Share first" c3
"$d" press "Start a new log"; sleep 1.5; logs "0915 Audio Dropout"
say close the menu; "$d" key 1 cmd shift; sleep 2; "$d" key 53; sleep 1; D=1228; clock 12280858; newday; ask "after the menu closed, must offer Share first" c4
"$d" press "Start a new log"; sleep 1.5; logs "0915 Audio Dropout"; "$d" key 20 cmd; words; pic c5
sudo date -r $((U0 + SECONDS - T0)) +%m%d%H%M | xargs sudo date > /dev/null
say trace; /usr/bin/log show --predicate 'eventMessage CONTAINS "EJTRACE"' --style compact --last 10d 2>&1 | tail -40
kill %1

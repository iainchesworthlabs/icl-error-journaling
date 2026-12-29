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
clock() { sudo date "1229$1" > /dev/null; }
sudo systemsetup -setusingnetworktime off > /dev/null 2>&1; sudo systemsetup -settimezone Africa/Nairobi > /dev/null 2>&1; date
T0=$SECONDS; U0=$(date +%s)
say start; open "$app"; sleep 5; for i in 1 2; do "$d" size 60 60 1440 900; done
say import; open -a "$app" "$RUNNER_TEMP/demo-setup.ejconfig"; sleep 2; on "Use this setup"; sleep 1.5
say details; on "Location not set"; pic 01-details; words
for f in "UNIT number" "Version" "Commit"; do on "$f"; done; pic 02-details
"$d" key 53; sleep 1; "$d" key 18 cmd
say a note by keyboard; clock 0934; "$d" key 45 cmd; sleep 0.5; "$d" type "Room 2 is ready"; "$d" key 36; sleep 1; pic 03-note
say log; for t in "0941 Wrong Response" "0958 Audio Dropout" "1022 Slow Response" "1047 Lost Connection" "1115 Audio Dropout"; do clock ${t%% *}; on "${t#* }" 2; sleep 0.8; done
say hold a tile for a note; pic 04-log
say undo; "$d" key 6 cmd; pic 05-undo; words | grep -i "entr"
say menu of an entry; on "Room 2 is ready" 1 right; pic 06-menu; words | tail -14; "$d" key 53
for n in 19 20 21; do "$d" key $n cmd; pic "10-tab-$n"; done
"$d" key 18 cmd; say menus; "$d" menus | grep -v "^ *$" | sed -n '20,90p'
say save as a text file; "$d" key 1 cmd shift; sleep 1.5; ondesk "Save as a text file"; sleep 2; desk; show "$out/desk.png" 12-save; "$d" key 36; sleep 2
find ~/Documents ~/Desktop ~/Downloads -name "*.txt" -print -exec cat {} \;
pic 13-saved; words | grep -i shared
say dark; osascript -e 'tell application "System Events" to tell appearance preferences to set dark mode to true'; pic 14-dark
say VoiceOver; open -a VoiceOver; sleep 4; "$d" tree | sed -n '8,40p'; desk; show "$out/desk.png" 15-voiceover; pkill -x VoiceOver
sudo date -r $((U0 + SECONDS - T0)) +%m%d%H%M | xargs sudo date > /dev/null
kill %1

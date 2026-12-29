#!/usr/bin/env bash
set -uo pipefail
d="$RUNNER_TEMP/drive"; swiftc -O -o "$d" tools/mac/drive.swift || exit 1
try() { echo "== $1"; shift; "$@" > "$RUNNER_TEMP/log.txt" 2>&1 & p=$!; sleep 6; export EJ_PID=$p; "$d" tree | head -30; "$d" at 1000 400 ; tail -5 "$RUNNER_TEMP/log.txt"; kill $p; sleep 1; }
QML=$(find "$QT_ROOT_DIR/bin" -name qml -maxdepth 1); echo "$QML"
try "plain window, Qt's own runner" "$QML" tools/mac/ax.qml
clean=(env -u QT_ROOT_DIR -u QT_PLUGIN_PATH -u QML2_IMPORT_PATH -u DYLD_LIBRARY_PATH -u DYLD_FRAMEWORK_PATH)
try "with a menu bar" "$QML" tools/mac/ax2.qml
cp -R "$1" "$RUNNER_TEMP/Copy.app"; c="$RUNNER_TEMP/Copy.app"
printf '<?xml version="1.0"?><plist version="1.0"><dict><key>com.apple.security.get-task-allow</key><true/></dict></plist>' > "$RUNNER_TEMP/e.plist"
codesign --force --sign - --entitlements "$RUNNER_TEMP/e.plist" "$c"
try "without the sandbox" "${clean[@]}" QT_LOGGING_RULES="qt.accessibility*=true" "$c/Contents/MacOS/field-test"; grep -v scenegraph "$RUNNER_TEMP/log.txt" | cut -c1-210 | head -50
"${clean[@]}" "$c/Contents/MacOS/field-test" > /dev/null 2>&1 & p=$!; sleep 6
cat > "$RUNNER_TEMP/l" <<'L'
expr -l objc -O -- [[[NSApplication sharedApplication] windows] description]
expr -l objc -O -- [[(NSWindow*)[[[NSApplication sharedApplication] windows] objectAtIndex:0] contentView] className]
expr -l objc -O -- (id)[[(NSWindow*)[[[NSApplication sharedApplication] windows] objectAtIndex:0] contentView] performSelector:@selector(childAccessibleElement)]
expr -l objc -O -- (id)[[(NSWindow*)[[[NSApplication sharedApplication] windows] objectAtIndex:0] contentView] accessibilityAttributeValue:@"AXChildren"]
expr -l objc -O -- (id)[(id)[[(NSWindow*)[[[NSApplication sharedApplication] windows] objectAtIndex:0] contentView] performSelector:@selector(childAccessibleElement)] accessibilityChildren]
detach
quit
L
sudo DevToolsSecurity -enable; (sleep 70; sudo pkill lldb) & sudo lldb -p $p -b -s "$RUNNER_TEMP/l" 2>&1 | cut -c1-500 | tail -80

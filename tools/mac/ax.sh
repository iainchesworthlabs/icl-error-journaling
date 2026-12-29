#!/usr/bin/env bash
set -uo pipefail
d="$RUNNER_TEMP/drive"; swiftc -O -o "$d" tools/mac/drive.swift || exit 1
try() { echo "== $1"; shift; "$@" > "$RUNNER_TEMP/log.txt" 2>&1 & p=$!; sleep 6; export EJ_PID=$p; "$d" tree | head -30; "$d" at 1000 400 ; tail -5 "$RUNNER_TEMP/log.txt"; kill $p; sleep 1; }
QML=$(find "$QT_ROOT_DIR/bin" -name qml -maxdepth 1); echo "$QML"
try "plain window, Qt's own runner" "$QML" tools/mac/ax.qml
clean=(env -u QT_ROOT_DIR -u QT_PLUGIN_PATH -u QML2_IMPORT_PATH -u DYLD_LIBRARY_PATH -u DYLD_FRAMEWORK_PATH)
try "Field Test" "${clean[@]}" "$1/Contents/MacOS/field-test"
try "Field Test, accessibility messages on" "${clean[@]}" QT_LOGGING_RULES="qt.accessibility*=true;qt.a11y*=true" "$1/Contents/MacOS/field-test"
ls "$1/Contents/Frameworks" | head -60

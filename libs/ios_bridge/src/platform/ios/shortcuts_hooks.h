// SPDX-License-Identifier: GPL-3.0-or-later
// The C functions between the App Intent (Swift, apps/app/packaging/ios/intents) and shortcuts.mm. It is the bridging
// header of the application's Swift code, so it holds nothing but C: C++ includes it inside extern "C".
#pragma once

/// Asks the application to log the error type with this id. Defined in shortcuts.mm. Call it on the main thread.
void ej_shortcut_log_requested(const char* type_id);

/// The file that holds the error types the action offers, as a JSON array of {"id", "name"}. Defined in shortcuts.mm. The
/// caller frees the string.
char* ej_shortcut_types_path(void);

/// Tells the system that the list of error types changed. Defined in Swift.
void ej_shortcut_types_changed(void);

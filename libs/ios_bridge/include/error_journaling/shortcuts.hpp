// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <functional>
#include <memory>
#include <string>
#include <vector>

namespace ej::bridge
{

/// An error type as the Shortcuts app lists it.
struct ShortcutErrorType
{
    std::string m_Id;
    std::string m_Name;

    friend bool operator==(const ShortcutErrorType&, const ShortcutErrorType&) = default;
};

/// The "Log an error" action of the Shortcuts app and the Action Button (docs/plan/v1.1.md, item 4). The action opens
/// the application and asks it to log an error type: it writes nothing itself, so the log has one writer.
class Shortcuts
{
public:
    Shortcuts() = default;
    Shortcuts(const Shortcuts&) = delete;
    Shortcuts& operator=(const Shortcuts&) = delete;
    virtual ~Shortcuts() = default;

    /// The error types that the action offers, in order. The list replaces the one before it. The system can ask for it
    /// when the application is not on screen, so the implementation keeps it on the device.
    virtual void publish(const std::vector<ShortcutErrorType>& types) = 0;

    /// Called on the main thread with the id of the error type to log. A request that came before the handler was set
    /// is given to it at once. An empty handler keeps the requests that follow.
    virtual void set_request_handler(std::function<void(const std::string& type_id)> handler) = 0;
};

[[nodiscard]] std::unique_ptr<Shortcuts> make_shortcuts();

} // namespace ej::bridge

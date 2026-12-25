// SPDX-License-Identifier: GPL-3.0-or-later
#include "error_journaling/shortcuts.hpp"

namespace ej::bridge
{

namespace
{

/// The action is for the iPhone and the iPad only.
class DesktopShortcuts final : public Shortcuts
{
public:
    void publish(const std::vector<ShortcutErrorType>& /*types*/) override {}
    void set_request_handler(std::function<void(const std::string& type_id)> /*handler*/) override {}
};

} // namespace

std::unique_ptr<Shortcuts> make_shortcuts()
{
    return std::make_unique<DesktopShortcuts>();
}

} // namespace ej::bridge

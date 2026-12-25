// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <filesystem>
#include <functional>
#include <memory>
#include <optional>
#include <string>

namespace ej::bridge
{

/// How a share sheet ended.
enum class ShareOutcome
{
    SHARED,      ///< The user chose an activity and it completed (the sheet's own Copy included).
    CANCELLED,   ///< The user dismissed the sheet, or chose an activity and backed out of it.
    UNAVAILABLE, ///< This platform cannot present a share sheet (the desktop stub).
    FAILED,      ///< The sheet could not be presented, the request was not valid, or the activity reported an error.
};

/// Where a share sheet that is a popover (on an iPad) points: the control that asked for it, as a rectangle in points
/// in the window's own coordinates. A phone shows the sheet from the bottom of the screen and ignores it.
struct ShareAnchor
{
    double m_X = 0;
    double m_Y = 0;
    double m_Width = 0;
    double m_Height = 0;

    friend bool operator==(const ShareAnchor&, const ShareAnchor&) = default;
};

/// What to share: exactly one of the two members is set.
struct ShareRequest
{
    std::string m_Text; ///< The export text, UTF-8. Empty when sharing a file.
    /// The name to offer when the text is saved as a file ("field-test-2026-11-07.txt"). A system sheet does not use
    /// it.
    std::string m_FileName;
    std::filesystem::path m_File; ///< A file to share (the configuration export). Empty when sharing text.
    /// The control the popover points at. Unset points it at the whole view, which is what a share without a control to
    /// point at (a prompt, the setup export) gets.
    std::optional<ShareAnchor> m_Anchor;
};

struct ShareResult
{
    ShareOutcome m_Outcome = ShareOutcome::UNAVAILABLE;
    /// The activity the user chose, e.g. "com.apple.UIKit.activity.CopyToPasteboard"; empty when none was.
    std::string m_ActivityType;
    /// The NSError domain and code only, never text or a path. For logs.
    std::string m_Detail;
};

using ShareCallback = std::function<void(const ShareResult&)>;

/// The system share sheet. Every call is made on the main thread and the callback is delivered on it.
class Share
{
public:
    Share() = default;
    Share(const Share&) = delete;
    Share& operator=(const Share&) = delete;
    virtual ~Share() = default;

    /// False on the desktop stub, so the interface can hide the share control there.
    [[nodiscard]] virtual bool available() const noexcept = 0;

    /// Presents the sheet. `done` is called exactly once. The iOS implementation calls it after this function has
    /// returned; the desktop stub calls it before. The request is valid (see SharePresenter): the implementation does
    /// not check it again.
    virtual void present(ShareRequest request, ShareCallback done) = 0;

    /// True where the app that receives a file may read it after the sheet has closed (Android: a mail draft attaches
    /// it when it is sent). SharePresenter then keeps a shared file until the next export, or the launch purge, and
    /// removes it at once only when the sheet could not be shown. False on iOS and the desktop: the file is removed as
    /// soon as the sheet ends.
    [[nodiscard]] virtual bool retains_shared_files() const noexcept
    {
        return false;
    }
};

/// ios/share.mm or desktop/share.cpp.
[[nodiscard]] std::unique_ptr<Share> make_share();

} // namespace ej::bridge

// SPDX-License-Identifier: GPL-3.0-or-later
#include "desktop/share_menu.hpp"

#include <catch2/catch_test_macros.hpp>

#include <QTest>
#include <vector>

using ej::bridge::Share;
using ej::bridge::ShareOutcome;
using ej::bridge::ShareRequest;
using ej::bridge::ShareResult;

TEST_CASE("A Mac has a share menu, which keeps a shared file", "[share-menu]")
{
    const std::unique_ptr<Share> menu = ej::desktop::make_share_menu();
    REQUIRE(menu != nullptr);
    CHECK(menu->available());
    CHECK(menu->retains_shared_files());
}

TEST_CASE("Without a window of the system a share fails once, after the call", "[share-menu]")
{
    const std::unique_ptr<Share> menu = ej::desktop::make_share_menu();
    REQUIRE(menu != nullptr);
    std::vector<ShareOutcome> ends;
    ShareRequest request;
    request.m_Text = "Tester: Sam Ex\u00E1mple";
    menu->present(request, [&ends](const ShareResult& result) { ends.push_back(result.m_Outcome); });
    CHECK(ends.empty());
    CHECK(QTest::qWaitFor([&ends] { return !ends.empty(); }));
    CHECK(ends == std::vector{ShareOutcome::FAILED});
}

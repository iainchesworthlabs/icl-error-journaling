// SPDX-License-Identifier: GPL-3.0-or-later
#include "desktop/session_end.hpp"

#include <catch2/catch_test_macros.hpp>

#include <QGuiApplication>
#include <QSessionManager>
#include <QTest>

using namespace ej::desktop;

TEST_CASE("What was typed is kept when the system says that the session is ending", "[session-end]")
{
    int flushed = 0;
    const SessionEnd end([&] { ++flushed; });
    // The argument is the session manager, which only the platform plugin can make and which the object does not use.
    alignas(QSessionManager) std::byte manager[sizeof(QSessionManager)]{};
    emit qGuiApp->commitDataRequest(reinterpret_cast<QSessionManager&>(manager));
    CHECK(flushed == 1);
}

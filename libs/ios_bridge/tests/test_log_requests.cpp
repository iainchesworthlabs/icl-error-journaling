// SPDX-License-Identifier: GPL-3.0-or-later
#include "error_journaling/log_requests.hpp"
#include "error_journaling/platform_services.hpp"

#include <catch2/catch_test_macros.hpp>

#include <QObject>
#include <QString>
#include <QUrl>
#include <fstream>
#include <iterator>
#include <string>

using ej::bridge::LogRequests;

TEST_CASE("log_requests.queue: requests are taken in order, a blank one is ignored and the list has a limit", "[unit]")
{
    LogRequests requests;
    int arrived = 0;
    int changed = 0;
    QObject::connect(&requests, &LogRequests::arrived, &requests, [&] { ++arrived; });
    QObject::connect(&requests, &LogRequests::changed, &requests, [&] { ++changed; });

    CHECK(requests.next().isEmpty());
    CHECK(requests.take().isEmpty());
    requests.request(QStringLiteral("  "));
    CHECK(arrived == 0);
    CHECK(changed == 0);

    requests.request(QStringLiteral(" Wrong Response "));
    requests.request(QStringLiteral("Unexpected Stop"));
    CHECK(arrived == 2);
    CHECK(requests.next() == QStringLiteral("Wrong Response"));
    CHECK(requests.take() == QStringLiteral("Wrong Response"));
    CHECK(requests.take() == QStringLiteral("Unexpected Stop"));
    CHECK(requests.next().isEmpty());
    CHECK(arrived == 2);
    CHECK(changed == 4);

    for (int i = 0; i < LogRequests::MAX_WAITING + 5; ++i)
    {
        requests.request(QString::number(i));
    }
    CHECK(arrived == 2 + LogRequests::MAX_WAITING);
}

TEST_CASE("log_requests.url: the widget's address names the error type, and any other address is ignored", "[unit]")
{
    LogRequests requests;
    for (const char* other : {"fieldtest://settings?type=Wrong%20Response", "https://log/?type=Wrong%20Response",
                              "fieldtest://log", "fieldtest://log?type=", "fieldtest://log?name=Wrong%20Response", ""})
    {
        INFO(other);
        requests.openUrl(QUrl(QString::fromLatin1(other)));
        CHECK(requests.next().isEmpty());
    }

    requests.openUrl(QUrl(QStringLiteral("fieldtest://log?type=Wrong%20Response")));
    CHECK(requests.take() == QStringLiteral("Wrong Response"));
    requests.openUrl(QUrl(QStringLiteral("fieldtest://log?type=Stop%20%26%20start%20%3D%20%C3%89cho%20%25")));
    CHECK(requests.take() == QString::fromUtf8("Stop & start = \xC3\x89"
                                               "cho %"));
}

TEST_CASE("log_requests.widget: the widget's Swift code writes the address that the application reads", "[unit]")
{
    std::ifstream file(EJ_WIDGET_SOURCE);
    REQUIRE(file.is_open());
    const std::string source{std::istreambuf_iterator<char>(file), {}};
    CHECK(source.find(std::string("scheme = \"") + LogRequests::URL_SCHEME + '"') != std::string::npos);
    CHECK(source.find(std::string("host = \"") + LogRequests::URL_HOST + '"') != std::string::npos);
    CHECK(source.find(std::string("name: \"") + LogRequests::URL_TYPE_KEY + '"') != std::string::npos);
}

TEST_CASE("shortcuts.stub: where there is no Shortcuts app, publishing a list asks for nothing", "[unit]")
{
    const auto shortcuts = ej::bridge::make_shortcuts();
    int asked = 0;
    shortcuts->set_request_handler([&](const std::string&) { ++asked; });
    shortcuts->publish({{.m_Id = "1", .m_Name = "Wrong Response"}});
    CHECK(asked == 0);
}

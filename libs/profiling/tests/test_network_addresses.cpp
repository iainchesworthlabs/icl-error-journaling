// SPDX-License-Identifier: GPL-3.0-or-later
#include "network_addresses.hpp"

#include <catch2/catch_test_macros.hpp>

#include <QHostAddress>
#include <QNetworkInterface>
#include <QStringList>

using ej::profiling::NetworkInterface;
using ej::profiling::reachable_addresses;

namespace
{

constexpr auto RUNS = QNetworkInterface::IsUp | QNetworkInterface::IsRunning;

QHostAddress at(const char* address)
{
    return QHostAddress(QString::fromLatin1(address));
}

} // namespace

TEST_CASE("A phone's address is that of its Wi-Fi, not of mobile data or a VPN", "[network]")
{
    const NetworkInterface loopback{.flags = RUNS | QNetworkInterface::IsLoopBack, .addresses = {at("127.0.0.1")}};
    const NetworkInterface mobile{.flags = RUNS | QNetworkInterface::IsPointToPoint, .addresses = {at("10.20.30.40")}};
    const NetworkInterface wifi{.flags = RUNS | QNetworkInterface::CanBroadcast,
                                .addresses = {at("fe80::1"), at("2001:db8::5"), at("192.168.1.78")}};
    CHECK(reachable_addresses({loopback, mobile, wifi}) == QStringList{"192.168.1.78"});
}

TEST_CASE("Every network that a computer may be on is listed", "[network]")
{
    const NetworkInterface cable{.flags = RUNS, .addresses = {at("192.168.1.87")}};
    const NetworkInterface wifi{.flags = RUNS, .addresses = {at("10.0.0.4")}};
    CHECK(reachable_addresses({cable, wifi}) == QStringList{"192.168.1.87", "10.0.0.4"});
}

TEST_CASE("An interface that is down, or has only a link's own address, is not listed", "[network]")
{
    const NetworkInterface down{.flags = {}, .addresses = {at("192.168.1.5")}};
    const NetworkInterface unplugged{.flags = QNetworkInterface::IsUp, .addresses = {at("192.168.1.6")}};
    const NetworkInterface alone{.flags = RUNS, .addresses = {at("169.254.10.20"), at("fe80::2")}};
    CHECK(reachable_addresses({down, unplugged, alone}).isEmpty());
    CHECK(reachable_addresses({}).isEmpty());
}

TEST_CASE("An IPv6 address is listed where there is no IPv4 one", "[network]")
{
    const NetworkInterface wifi{.flags = RUNS, .addresses = {at("fe80::1"), at("2001:db8::5")}};
    CHECK(reachable_addresses({wifi}) == QStringList{"2001:db8::5"});
}

TEST_CASE("This device's own addresses are addresses a computer can type", "[network]")
{
    for (const QString& text : ej::profiling::device_addresses())
    {
        INFO(text.toStdString());
        const QHostAddress address(text);
        CHECK_FALSE(address.isNull());
        CHECK_FALSE(address.isLoopback());
    }
}

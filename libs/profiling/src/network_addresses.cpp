// SPDX-License-Identifier: GPL-3.0-or-later
#include "network_addresses.hpp"

#include <QAbstractSocket>
#include <QHostAddress>
#include <QList>
#include <QNetworkAddressEntry>
#include <QNetworkInterface>
#include <QStringList>

namespace ej::profiling
{

QStringList reachable_addresses(const QList<NetworkInterface>& interfaces)
{
    constexpr auto RUNS = QNetworkInterface::IsUp | QNetworkInterface::IsRunning;
    constexpr auto ELSEWHERE = QNetworkInterface::IsLoopBack | QNetworkInterface::IsPointToPoint;
    QStringList version_4;
    QStringList version_6;
    for (const NetworkInterface& link : interfaces)
    {
        if ((link.flags & RUNS) != RUNS || (link.flags & ELSEWHERE))
        {
            continue;
        }
        for (const QHostAddress& address : link.addresses)
        {
            if (!address.isLoopback() && !address.isLinkLocal())
            {
                const bool is_4 = address.protocol() == QAbstractSocket::IPv4Protocol;
                (is_4 ? version_4 : version_6).push_back(address.toString());
            }
        }
    }
    return version_4.isEmpty() ? version_6 : version_4;
}

QStringList device_addresses()
{
    QList<NetworkInterface> found;
    for (const QNetworkInterface& link : QNetworkInterface::allInterfaces())
    {
        QList<QHostAddress> addresses;
        for (const QNetworkAddressEntry& entry : link.addressEntries())
        {
            addresses.push_back(entry.ip());
        }
        found.push_back({.flags = link.flags(), .addresses = addresses});
    }
    return reachable_addresses(found);
}

} // namespace ej::profiling

// SPDX-License-Identifier: GPL-3.0-or-later
#include "error_journaling/log_requests.hpp"

#include <QUrl>
#include <QUrlQuery>

namespace ej::bridge
{

QString LogRequests::next() const
{
    return m_Waiting.isEmpty() ? QString() : m_Waiting.first();
}

void LogRequests::request(const QString& type)
{
    const QString text = type.trimmed();
    if (text.isEmpty() || m_Waiting.size() >= MAX_WAITING)
    {
        return;
    }
    m_Waiting.append(text);
    emit changed();
    emit arrived();
}

QString LogRequests::take()
{
    if (m_Waiting.isEmpty())
    {
        return {};
    }
    const QString type = m_Waiting.takeFirst();
    emit changed();
    return type;
}

void LogRequests::openUrl(const QUrl& url)
{
    if (url.scheme() != QLatin1String(URL_SCHEME) || url.host() != QLatin1String(URL_HOST))
    {
        return;
    }
    request(QUrlQuery(url).queryItemValue(QLatin1String(URL_TYPE_KEY), QUrl::FullyDecoded));
}

} // namespace ej::bridge

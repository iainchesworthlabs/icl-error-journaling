// SPDX-License-Identifier: GPL-3.0-or-later
#include "viewmodel/whats_new_state.hpp"

#include <QSettings>
#include <utility>

namespace ej::viewmodel
{

namespace
{
const QString KEY_SEEN = QStringLiteral("whatsNew/seenVersion");
// The last version that kept no file.
const QVersionNumber LAST_WITHOUT_FILE{1, 0, 1};
} // namespace

WhatsNewState::WhatsNewState(QString file, const QString& version, QObject* parent)
    : QObject(parent), m_File(std::move(file)), m_Version(QVersionNumber::fromString(version)),
      m_Seen(LAST_WITHOUT_FILE)
{
    if (!m_File.isEmpty())
    {
        const QSettings settings(m_File, QSettings::IniFormat);
        const QVersionNumber stored = QVersionNumber::fromString(settings.value(KEY_SEEN).toString());
        if (!stored.isNull())
        {
            m_Seen = stored;
        }
    }
}

bool WhatsNewState::includes(const QString& version) const
{
    const QVersionNumber asked = QVersionNumber::fromString(version);
    return !asked.isNull() && asked <= m_Version;
}

bool WhatsNewState::isNew(const QString& version) const
{
    return includes(version) && QVersionNumber::fromString(version) > m_Seen;
}

void WhatsNewState::markSeen()
{
    if (m_Seen >= m_Version)
    {
        return;
    }
    m_Seen = m_Version;
    if (m_File.isEmpty())
    {
        return;
    }
    QSettings settings(m_File, QSettings::IniFormat);
    settings.setValue(KEY_SEEN, m_Seen.toString());
    settings.sync();
}

} // namespace ej::viewmodel

// SPDX-License-Identifier: GPL-3.0-or-later
// The share panel of a computer over a stand-in for ShareDesk. The save window is not shown here, because it would wait
// for a person: what it does when it is accepted or closed is called instead.
#include "rig/ui_rig.hpp"

#include <catch2/catch_test_macros.hpp>

#include <QMetaObject>
#include <QQuickItem>
#include <QStringList>
#include <QUrl>
#include <chrono>

using namespace ej::ui;
using namespace std::chrono_literals;

namespace
{

class FakeDesk : public QObject
{
    Q_OBJECT

public:
    Q_INVOKABLE void copy()
    {
        m_Calls.append(QStringLiteral("copy"));
    }
    Q_INVOKABLE void saveTo(const QUrl& place)
    {
        m_Calls.append(QStringLiteral("save ") + place.fileName());
    }
    Q_INVOKABLE void cancel()
    {
        m_Calls.append(QStringLiteral("cancel"));
    }

    QStringList m_Calls;

signals:
    void asked(bool isText, const QString& fileName);
};

struct Panel
{
    Panel() : item(rig.load(QStringLiteral("SharePanel"), {{QStringLiteral("desk"), QVariant::fromValue(&desk)}}))
    {
        INFO(rig.errors().toStdString());
        REQUIRE(item != nullptr);
    }

    void ask()
    {
        emit desk.asked(true, QStringLiteral("field-test-2026-11-07.txt"));
        rig.advance(500ms);
    }
    [[nodiscard]] bool is_open() const
    {
        return item->property("isOpen").toBool();
    }

    FakeDesk desk;
    UiRig rig;
    QQuickItem* item;
};

} // namespace

TEST_CASE("share_panel.copy: a text opens the sheet, and Copy answers once and closes it", "[ui][share]")
{
    Panel panel;
    CHECK_FALSE(panel.is_open());
    panel.ask();
    CHECK(panel.is_open());
    CHECK(panel.desk.m_Calls.isEmpty());

    panel.rig.tap(panel.rig.find_item(QStringLiteral("shareSheetCopy")));
    panel.rig.advance(500ms);
    CHECK_FALSE(panel.is_open());
    CHECK(panel.desk.m_Calls == QStringList{QStringLiteral("copy")});
}

TEST_CASE("share_panel.cancel: a sheet that is closed cancels the share", "[ui][share]")
{
    Panel panel;
    panel.ask();
    REQUIRE(QMetaObject::invokeMethod(panel.rig.find_item(QStringLiteral("shareSheet")), "close"));
    panel.rig.advance(500ms);
    CHECK(panel.desk.m_Calls == QStringList{QStringLiteral("cancel")});
}

TEST_CASE("share_panel.save: the place from the save window goes to the desk, and a closed window cancels",
          "[ui][share]")
{
    Panel panel;
    REQUIRE(QMetaObject::invokeMethod(panel.item, "receivePlace",
                                      Q_ARG(QUrl, QUrl(QStringLiteral("file:///home/sam/my%20log.txt")))));
    REQUIRE(QMetaObject::invokeMethod(panel.item, "receiveNoPlace"));
    CHECK(panel.desk.m_Calls == QStringList{QStringLiteral("save my log.txt"), QStringLiteral("cancel")});
}

#include "share_panel_test.moc"

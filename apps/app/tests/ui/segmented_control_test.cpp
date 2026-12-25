// SPDX-License-Identifier: GPL-3.0-or-later
// SegmentedControl: segmented_control.select, its voiceover, layout and cross-cutting checks.
#include "input_components_support.hpp"
#include "rig/ui_checks.hpp"
#include "rig/ui_rig.hpp"

#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

#include <QAccessible>
#include <QQuickItem>
#include <QSignalSpy>
#include <vector>

using namespace ej::ui;
using namespace ej::ui::input;

namespace
{

// The screen owns the selection.
constexpr auto RANGE = R"(
    property int range: 0
    SegmentedControl {
        objectName: "range"
        x: Theme.space.screenMargin
        y: 100
        width: host.width - 2 * Theme.space.screenMargin
        accessibleName: "Days"
        labels: ["7 days", "30 days", "All"]
        currentIndex: host.range
        onSelected: index => host.range = index
    })";

struct Fixture
{
    Fixture()
    {
        REQUIRE(load_host(rig, QString::fromUtf8(RANGE)) != nullptr);
        INFO(rig.errors().toStdString());
        control = rig.find(QStringLiteral("range"));
        REQUIRE(control != nullptr);
        for (const Node& node : rig.tree(control))
        {
            if (node.m_Item->objectName() == QStringLiteral("segment"))
            {
                segments.push_back(node.m_Item);
            }
        }
        REQUIRE(segments.size() == 3);
    }

    /// Which segments show the tick, as "100".
    [[nodiscard]] std::string ticks()
    {
        std::string out;
        for (QQuickItem* segment : segments)
        {
            bool shown = false;
            for (const Node& node : rig.tree(segment))
            {
                shown = shown || (node.m_Item->objectName() == QStringLiteral("segmentTick") && node.m_Visible);
            }
            out += shown ? '1' : '0';
        }
        return out;
    }

    UiRig rig;
    QQuickItem* control = nullptr;
    std::vector<QQuickItem*> segments;
};

} // namespace

TEST_CASE("segmented_control.select: a tap reports the choice, and the screen's index has the tick",
          "[ui][segmented_control]")
{
    Fixture f;
    QSignalSpy selected(f.control, SIGNAL(selected(int)));
    CHECK(f.ticks() == "100");
    f.rig.tap(f.segments[2]);
    REQUIRE(selected.count() == 1);
    CHECK(selected.at(0).at(0).toInt() == 2);
    CHECK(f.ticks() == "001");

    // Dates that the person set are none of the choices.
    require_root(f.rig)->setProperty("range", 3);
    f.rig.layout();
    CHECK(f.ticks() == "000");
}

TEST_CASE("segmented_control.voiceover: each choice is a radio button with its state", "[ui][segmented_control]")
{
    Fixture f;
    CHECK(require_interface(f.control)->text(QAccessible::Name) == QStringLiteral("Days"));
    QAccessibleInterface* second = require_interface(f.segments[1]);
    CHECK(second->role() == QAccessible::RadioButton);
    CHECK(second->text(QAccessible::Name) == QStringLiteral("30 days"));
    CHECK_FALSE(second->state().checked);
    press_action(f.segments[1]);
    CHECK(second->state().checked);
    CHECK_FALSE(require_interface(f.segments[0])->state().checked);
}

TEST_CASE("segmented_control.layout: the choices share the width and are as high as the highest",
          "[ui][segmented_control]")
{
    Fixture f;
    const QRectF track = f.rig.geometry(f.control);
    CHECK(f.rig.geometry(f.segments[0]).left() == track.left() + 2);
    CHECK(f.rig.geometry(f.segments[2]).right() == Catch::Approx(track.right() - 2));
    f.rig.set_text_scale(3.1);
    const double height = f.rig.geometry(f.segments[0]).height();
    CHECK(height > 44);
    CHECK(f.rig.geometry(f.segments[1]).height() == height);
    CHECK(f.rig.geometry(f.segments[2]).height() == height);
    expect_clean(check_text_scale(f.rig));
    // The longest word does not fit in a third of the width at this size, so each choice has a line of its own.
    CHECK(f.rig.geometry(f.segments[0]).width() == Catch::Approx(track.width() - 4));
    CHECK(f.rig.geometry(f.segments[1]).top() > f.rig.geometry(f.segments[0]).top() + height);
}

TEST_CASE(
    "segmented_control.cross_cutting: names, targets, order and text scale, in light, dark and with Reduce Motion",
    "[ui][segmented_control]")
{
    Fixture f;
    expect_clean(check_everything(f.rig));
    f.rig.set_dark(true);
    expect_clean(check_everything(f.rig));
    f.rig.set_reduce_motion(true);
    expect_clean(check_motion_reduced(f.rig));
}

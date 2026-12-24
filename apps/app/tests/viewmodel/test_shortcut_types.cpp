// SPDX-License-Identifier: GPL-3.0-or-later
#include "error_journaling/shortcuts.hpp"
#include "settings_rig.hpp"
#include "viewmodel/shortcut_types.hpp"

#include <catch2/catch_test_macros.hpp>

#include <QString>
#include <algorithm>
#include <functional>
#include <string>
#include <vector>

using namespace ej;
using namespace ej::test;

namespace
{

class FakeShortcuts final : public bridge::Shortcuts
{
public:
    void publish(const std::vector<bridge::ShortcutErrorType>& types) override
    {
        m_Published.push_back(types);
    }
    void set_request_handler(std::function<void(const std::string&)> /*handler*/) override {}

    std::vector<std::vector<bridge::ShortcutErrorType>> m_Published;
};

} // namespace

TEST_CASE("The action offers the error types in use, in the order of the list, and follows the setup",
          "[viewmodel][shortcuts]")
{
    SettingsRig rig;
    FakeShortcuts shortcuts;
    const viewmodel::ShortcutTypes types(rig.m_Settings, shortcuts);
    CHECK(shortcuts.m_Published.empty());

    rig.load_sample();
    REQUIRE(shortcuts.m_Published.size() == 1);
    const Configuration sample = sample_configuration();
    REQUIRE(shortcuts.m_Published[0].size() == sample.m_ErrorTypes.size());
    CHECK(shortcuts.m_Published[0][0].m_Name == sample.m_ErrorTypes[0].m_Name);
    CHECK(shortcuts.m_Published[0][0].m_Id == sample.m_ErrorTypes[0].m_Id.format());

    const QString first = QString::fromStdString(sample.m_ErrorTypes[0].m_Id.format());
    REQUIRE(rig.m_Settings.retireErrorType(first).isEmpty());
    rig.commit();
    REQUIRE(shortcuts.m_Published.size() == 2);
    CHECK(shortcuts.m_Published[1].size() == sample.m_ErrorTypes.size() - 1);
    CHECK(shortcuts.m_Published[1][0].m_Name == sample.m_ErrorTypes[1].m_Name);

    // Made with a setup in force: it publishes at once.
    FakeShortcuts later;
    const viewmodel::ShortcutTypes again(rig.m_Settings, later);
    REQUIRE(later.m_Published.size() == 1);
    CHECK(later.m_Published[0] == shortcuts.m_Published[1]);
}

TEST_CASE("A request names an error type by its id or its name, and a type that is not in use is not found",
          "[viewmodel][shortcuts]")
{
    SettingsRig rig;
    CHECK(rig.m_Settings.errorTypeFor(QStringLiteral("Wrong Response")).isEmpty());
    rig.load_sample();
    const Configuration sample = sample_configuration();
    const auto wrong = std::ranges::find(sample.m_ErrorTypes, std::string("Wrong Response"), &ErrorType::m_Name);
    REQUIRE(wrong != sample.m_ErrorTypes.end());
    const QString id = QString::fromStdString(wrong->m_Id.format());

    CHECK(rig.m_Settings.errorTypeFor(id) == id);
    CHECK(rig.m_Settings.errorTypeFor(QStringLiteral("Wrong Response")) == id);
    CHECK(rig.m_Settings.errorTypeFor(QStringLiteral(" wrong RESPONSE ")) == id);
    CHECK(rig.m_Settings.errorTypeFor(QStringLiteral("Wrong")).isEmpty());
    CHECK(rig.m_Settings.errorTypeFor(QString()).isEmpty());

    REQUIRE(rig.m_Settings.retireErrorType(id).isEmpty());
    rig.commit();
    CHECK(rig.m_Settings.errorTypeFor(id).isEmpty());
    CHECK(rig.m_Settings.errorTypeFor(QStringLiteral("Wrong Response")).isEmpty());
}

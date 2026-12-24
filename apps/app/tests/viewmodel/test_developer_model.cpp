// SPDX-License-Identifier: GPL-3.0-or-later
// The model of the Developer page: what each build does by default, the switches and where they are kept, and the
// launch. The profiler is a stand-in, so nothing listens on the machine that runs the tests.
#include "support/fake_profiler.hpp"
#include "viewmodel/developer_model.hpp"

#include <catch2/catch_test_macros.hpp>

#include <QFile>
#include <QSignalSpy>
#include <QString>
#include <QStringList>
#include <QTemporaryDir>
#include <optional>
#include <tuple>

using ej::bridge::BuildChannel;
using ej::test::FakeProfiler;
using ej::viewmodel::DeveloperModel;
using ej::viewmodel::DeveloperSettings;

TEST_CASE("developer.default: only a Debug and a TestFlight build profile by default and list the page", "[developer]")
{
    FakeProfiler profiler;
    for (const auto& [channel, key, on] :
         {std::tuple{BuildChannel::DEBUG, "debug", true}, std::tuple{BuildChannel::TESTFLIGHT, "testflight", true},
          std::tuple{BuildChannel::APP_STORE, "app_store", false}, std::tuple{BuildChannel::RELEASE, "release", false}})
    {
        INFO(key);
        const DeveloperModel model(channel, DeveloperSettings(), profiler.hooks());
        CHECK(model.channel() == key);
        CHECK(ej::viewmodel::profiling_by_default(channel) == on);
        CHECK(model.profilingOn() == on);
        CHECK(model.listed() == on);
    }
    // Reading what a build does starts nothing.
    CHECK(profiler.m_Starts == 0);
}

TEST_CASE("developer.switch: on in an App Store build starts the profiler now and at the next launch", "[developer]")
{
    const QTemporaryDir folder;
    const QString file = folder.filePath("developer.ini");
    FakeProfiler profiler;
    DeveloperModel model(BuildChannel::APP_STORE, DeveloperSettings(file), profiler.hooks());
    CHECK(model.profilingStatus() == "off");
    const QSignalSpy changed(&model, &DeveloperModel::changed);

    model.setProfilingOn(true);
    CHECK(profiler.m_Starts == 1);
    CHECK(changed.count() == 1);
    CHECK(model.profilingOn());
    CHECK(model.profilingStatus() == "listening");
    CHECK(DeveloperSettings(file).profiling() == std::optional<bool>(true));

    // Tracy cannot stop while the application runs. Off is the default here, so no choice is kept.
    model.setProfilingOn(false);
    CHECK(profiler.m_Starts == 1);
    CHECK_FALSE(model.profilingOn());
    CHECK(model.profilingStatus() == "stopping");
    CHECK_FALSE(DeveloperSettings(file).profiling().has_value());
}

TEST_CASE("developer.switch: off in a TestFlight build is kept", "[developer]")
{
    const QTemporaryDir folder;
    const QString file = folder.filePath("developer.ini");
    FakeProfiler profiler;
    DeveloperModel model(BuildChannel::TESTFLIGHT, DeveloperSettings(file), profiler.hooks());
    CHECK_FALSE(QFile::exists(file));
    model.setProfilingOn(false);
    CHECK_FALSE(model.profilingOn());
    CHECK(DeveloperSettings(file).profiling() == std::optional<bool>(false));
    CHECK(profiler.m_Starts == 0);
}

TEST_CASE("developer.status: the page hears when a computer connects", "[developer]")
{
    FakeProfiler profiler;
    profiler.m_Started = true;
    DeveloperModel model(BuildChannel::TESTFLIGHT, DeveloperSettings(), profiler.hooks());
    model.refresh();
    const QSignalSpy changed(&model, &DeveloperModel::changed);
    model.refresh();
    CHECK(changed.count() == 0);
    profiler.m_Connected = true;
    model.refresh();
    CHECK(changed.count() == 1);
    CHECK(model.profilingStatus() == "connected");
}

TEST_CASE("developer.lifecycle: coming back opens the profiler's port again, if it runs", "[developer]")
{
    FakeProfiler profiler;
    DeveloperModel model(BuildChannel::RELEASE, DeveloperSettings(), profiler.hooks());
    model.set_application_active(false);
    model.set_application_active(true);
    CHECK(profiler.m_Listens == 0);

    profiler.m_Started = true;
    model.set_application_active(true); // it was in front already
    CHECK(profiler.m_Listens == 0);
    model.set_application_active(false);
    CHECK(profiler.m_Listens == 0);
    model.set_application_active(true);
    CHECK(profiler.m_Listens == 1);
}

TEST_CASE("developer.screen: the model says once that a screen shows", "[developer]")
{
    FakeProfiler profiler;
    DeveloperModel model(BuildChannel::RELEASE, DeveloperSettings(), profiler.hooks());
    const QSignalSpy changed(&model, &DeveloperModel::screenChanged);
    model.setScreen("log");
    model.setScreen("log");
    CHECK(model.screen() == "log");
    CHECK(changed.count() == 1);
    model.setScreen("settings");
    CHECK(changed.count() == 2);
}

TEST_CASE("developer.addresses: they are given while the profiler runs, and follow the network", "[developer]")
{
    FakeProfiler profiler;
    DeveloperModel model(BuildChannel::TESTFLIGHT, DeveloperSettings(), profiler.hooks());
    CHECK(model.addresses().isEmpty());
    profiler.m_Started = true;
    CHECK(model.addresses() == QStringList{"192.0.2.78"});

    model.refresh();
    const QSignalSpy changed(&model, &DeveloperModel::changed);
    model.refresh();
    CHECK(changed.count() == 0);
    profiler.m_Addresses = {"192.0.2.4", "192.0.2.78"};
    model.refresh();
    CHECK(changed.count() == 1);
    CHECK(model.addresses() == profiler.m_Addresses);
    profiler.m_Addresses.clear();
    model.refresh();
    CHECK(changed.count() == 2);
}

TEST_CASE("developer.wait: waiting for Tracy is for one launch and starts nothing now", "[developer]")
{
    const QTemporaryDir folder;
    const DeveloperSettings settings(folder.filePath("developer.ini"));
    FakeProfiler profiler;
    DeveloperModel model(BuildChannel::RELEASE, settings, profiler.hooks());
    CHECK(DeveloperModel::launchWaitSeconds() == 10);
    CHECK_FALSE(model.waitNextLaunch());
    model.setWaitNextLaunch(true);
    CHECK(model.waitNextLaunch());
    CHECK(profiler.m_Starts == 0);

    CHECK(settings.take_launch_wait());
    CHECK_FALSE(settings.take_launch_wait());
    CHECK_FALSE(model.waitNextLaunch());

    model.setWaitNextLaunch(true);
    model.setWaitNextLaunch(false);
    CHECK_FALSE(settings.launch_wait());
}

TEST_CASE("developer.unavailable: a build without Tracy has nothing to switch", "[developer]")
{
    const QTemporaryDir folder;
    const DeveloperSettings settings(folder.filePath("developer.ini"));
    FakeProfiler profiler;
    profiler.m_Available = false;
    DeveloperModel model(BuildChannel::TESTFLIGHT, settings, profiler.hooks());
    model.setProfilingOn(true);
    model.setWaitNextLaunch(true);
    CHECK_FALSE(model.profilingAvailable());
    CHECK_FALSE(model.profilingOn());
    CHECK_FALSE(model.waitNextLaunch());
    CHECK(profiler.m_Starts == 0);
    CHECK_FALSE(settings.profiling().has_value());
    CHECK_FALSE(settings.launch_wait());
}

TEST_CASE("developer.launch: the profiler starts by the build's default, by the choice, or to wait for Tracy",
          "[developer]")
{
    const QTemporaryDir folder;
    const DeveloperSettings settings(folder.filePath("developer.ini"));
    const auto launch = [&settings](FakeProfiler& profiler, BuildChannel channel)
    { return ej::viewmodel::start_profiler_at_launch(profiler.hooks(), channel, settings); };

    FakeProfiler testflight;
    CHECK(launch(testflight, BuildChannel::TESTFLIGHT));
    CHECK(testflight.m_Starts == 1);
    CHECK(testflight.m_Waited.count() == 0);
    FakeProfiler store;
    CHECK_FALSE(launch(store, BuildChannel::APP_STORE));
    CHECK(store.m_Starts == 0);

    settings.set_profiling(true);
    CHECK(launch(store, BuildChannel::APP_STORE));
    settings.set_profiling(false);
    FakeProfiler refused;
    CHECK_FALSE(launch(refused, BuildChannel::TESTFLIGHT));
    CHECK(refused.m_Starts == 0);

    // The wait wins over the switch, for one launch.
    settings.set_launch_wait(true);
    FakeProfiler waiting;
    CHECK(launch(waiting, BuildChannel::TESTFLIGHT));
    CHECK(waiting.m_Waited == ej::viewmodel::LAUNCH_WAIT);
    FakeProfiler after;
    CHECK_FALSE(launch(after, BuildChannel::TESTFLIGHT));
    CHECK(after.m_Starts == 0);
}

TEST_CASE("developer.settings: without a file the switches are kept nowhere", "[developer]")
{
    const DeveloperSettings nowhere;
    nowhere.set_profiling(true);
    nowhere.set_launch_wait(true);
    CHECK_FALSE(nowhere.profiling().has_value());
    CHECK_FALSE(nowhere.launch_wait());
}

TEST_CASE("developer.program: the application's own model uses the program's profiler and starts nothing",
          "[developer]")
{
    const DeveloperModel model(BuildChannel::RELEASE, DeveloperSettings());
    CHECK(model.profilingAvailable() == ej::viewmodel::program_profiler().available());
    CHECK(model.profilingStatus() == "off");
}

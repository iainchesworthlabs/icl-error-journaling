// SPDX-License-Identifier: GPL-3.0-or-later
//
// SameThreadStorageGateway, the gateway of the trial in a browser: when jobs and completions run, the order, shutdown.
#include "support/memory_storage.hpp"
#include "support/test_clock.hpp"
#include "viewmodel/same_thread_storage_gateway.hpp"

#include <catch2/catch_test_macros.hpp>

#include <QCoreApplication>
#include <memory>
#include <vector>

using namespace ej;
using namespace ej::test;
using namespace ej::viewmodel;

namespace
{

class Resources final : public StorageResources
{
public:
    explicit Resources(StorageContext& context) : m_Context(context) {}
    [[nodiscard]] StorageContext& context() override
    {
        return m_Context;
    }

private:
    StorageContext& m_Context;
};

StorageFactory resources_of(MemoryStorage& storage)
{
    return [&storage]() -> std::unique_ptr<StorageResources> { return std::make_unique<Resources>(storage.context()); };
}

} // namespace

TEST_CASE("A job and its completion run from the event loop and not inside post", "[viewmodel][gateway][samethread]")
{
    TestClock clock;
    MemoryStorage storage(clock);
    SameThreadStorageGateway gateway(resources_of(storage));
    bool ran = false;
    bool completed = false;

    gateway.post([&](StorageContext& context)
                 { ran = &context == &storage.context(); }, [&] { completed = ran; });
    CHECK_FALSE(ran);
    CHECK(gateway.outstanding() == 1);

    QCoreApplication::processEvents();
    CHECK(ran);
    CHECK(completed);
    CHECK(gateway.outstanding() == 0);
}

TEST_CASE("Jobs run in submission order, also the ones that a completion posts", "[viewmodel][gateway][samethread]")
{
    TestClock clock;
    MemoryStorage storage(clock);
    SameThreadStorageGateway gateway(resources_of(storage));
    std::vector<int> ran;
    const auto job = [&ran](int number) { return [&ran, number](StorageContext&) { ran.push_back(number); }; };

    gateway.post(job(1), [&] { gateway.post(job(3), [] {}); });
    gateway.post(job(2), [] {});
    gateway.drain();

    CHECK(ran == std::vector<int>{1, 2, 3});
    CHECK(gateway.outstanding() == 0);
    // The calls that were queued for the jobs find nothing to do.
    QCoreApplication::processEvents();
    CHECK(ran.size() == 3);
}

TEST_CASE("Destroying the same-thread gateway runs the queued jobs and drops their completions",
          "[viewmodel][gateway][samethread]")
{
    TestClock clock;
    MemoryStorage storage(clock);
    int ran = 0;
    int completed = 0;
    {
        SameThreadStorageGateway gateway(resources_of(storage));
        gateway.post([&](StorageContext&) { ++ran; }, [&] { ++completed; });
        gateway.post([&](StorageContext&) { ++ran; }, [&] { ++completed; });
    }
    QCoreApplication::processEvents();
    CHECK(ran == 2);
    CHECK(completed == 0);
}

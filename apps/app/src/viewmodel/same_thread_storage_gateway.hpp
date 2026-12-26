// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "viewmodel/storage_gateway.hpp"

#include <cstddef>
#include <deque>
#include <memory>

namespace ej::viewmodel
{

/// The gateway for a platform that has one thread: the browser, whose store is in memory, so that a job is short. A job
/// and its completion run from the event loop of the thread that made the gateway, in submission order, and never
/// inside `post`.
///
/// Destroying the gateway runs the jobs that are queued, without their completions, as `ThreadedStorageGateway` does.
class SameThreadStorageGateway final : public StorageGateway
{
public:
    /// Calls `factory` at once.
    explicit SameThreadStorageGateway(StorageFactory factory);
    ~SameThreadStorageGateway() override;

    void post(Work work, Completion completion) override;
    void drain() override;

    /// Jobs that have not run.
    [[nodiscard]] std::size_t outstanding() const;

private:
    struct Job
    {
        Work m_Work;
        Completion m_Completion;
    };

    void run_next();

    std::unique_ptr<StorageResources> m_Resources;
    std::deque<Job> m_Queue;
    // The queued calls go to this object, which removes them when it is destroyed.
    std::unique_ptr<QObject> m_Receiver;
};

} // namespace ej::viewmodel

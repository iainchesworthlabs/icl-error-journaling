// SPDX-License-Identifier: GPL-3.0-or-later
#include "viewmodel/storage_gateway.hpp"

#include "error_journaling/profiling/zones.hpp"
#include "viewmodel/delivery_receiver.hpp"

#include <QCoreApplication>
#include <QMetaObject>
#include <QObject>
#include <QThread>
#include <exception>

namespace ej::viewmodel
{

namespace
{

/// A context the caller keeps.
class BorrowedResources final : public StorageResources
{
public:
    explicit BorrowedResources(StorageContext& context) : m_Context(context) {}

    [[nodiscard]] StorageContext& context() override
    {
        return m_Context;
    }

private:
    StorageContext& m_Context;
};

} // namespace

ThreadedStorageGateway::ThreadedStorageGateway(StorageFactory factory)
    : m_Factory(std::move(factory)), m_Receiver(std::make_unique<DeliveryReceiver>([this] { deliver_finished(); }))
{
    m_Thread = std::thread([this] { run_loop(); });
}

ThreadedStorageGateway::ThreadedStorageGateway(StorageContext& borrowed)
    : ThreadedStorageGateway(StorageFactory([&borrowed]() -> std::unique_ptr<StorageResources>
                                            { return std::make_unique<BorrowedResources>(borrowed); }))
{
}

ThreadedStorageGateway::~ThreadedStorageGateway()
{
    {
        const std::lock_guard lock(m_Mutex);
        m_Stopping = true;
    }
    m_WorkAvailable.notify_all();
    // The loop leaves only when the queue is empty, so every queued job runs.
    m_Thread.join();
    // Completions still posted are removed with the receiver and never called.
    m_Receiver.reset();
    m_Finished.clear();
}

void ThreadedStorageGateway::post(Work work, Completion completion)
{
    std::size_t outstanding = 0;
    {
        const std::lock_guard lock(m_Mutex);
        m_Queue.push_back(Job{std::move(work), std::move(completion)});
        outstanding = ++m_Outstanding;
    }
    EJ_PROFILE_PLOT("storage: jobs waiting", static_cast<double>(outstanding));
    m_WorkAvailable.notify_one();
}

void ThreadedStorageGateway::drain()
{
    EJ_PROFILE_ZONE("storage: drain");
    const bool on_receiver_thread = QThread::currentThread() == m_Receiver->thread();
    while (true)
    {
        {
            std::unique_lock lock(m_Mutex);
            m_Idle.wait(lock, [this] { return m_Queue.empty() && !m_Busy; });
            if (!on_receiver_thread)
            {
                return;
            }
        }
        // Deliver the completions of the jobs that have finished. They may post more jobs.
        QCoreApplication::sendPostedEvents(m_Receiver.get(), 0);
        const std::lock_guard lock(m_Mutex);
        if (m_Outstanding == 0)
        {
            return;
        }
    }
}

std::size_t ThreadedStorageGateway::outstanding() const
{
    const std::lock_guard lock(m_Mutex);
    return m_Outstanding;
}

std::thread::id ThreadedStorageGateway::storage_thread_id() const
{
    const std::lock_guard lock(m_Mutex);
    return m_StorageThreadId;
}

void ThreadedStorageGateway::run_loop()
{
    EJ_PROFILE_THREAD("storage");
    {
        const std::lock_guard lock(m_Mutex);
        m_StorageThreadId = std::this_thread::get_id();
    }
    const std::unique_ptr<StorageResources> resources = m_Factory();
    if (!resources) [[unlikely]]
    {
        // A broken invariant of the composition root, not a condition to recover from.
        std::terminate();
    }
    StorageContext& context = resources->context();

    while (true)
    {
        Job job;
        {
            std::unique_lock lock(m_Mutex);
            m_WorkAvailable.wait(lock, [this] { return m_Stopping || !m_Queue.empty(); });
            if (m_Queue.empty())
            {
                break;
            }
            job = std::move(m_Queue.front());
            m_Queue.pop_front();
            m_Busy = true;
        }

        if (job.m_Work)
        {
            EJ_PROFILE_ZONE("storage: job");
            job.m_Work(context);
        }
        deliver(std::move(job.m_Completion));

        {
            const std::lock_guard lock(m_Mutex);
            m_Busy = false;
        }
        m_Idle.notify_all();
    }
}

void ThreadedStorageGateway::deliver(Completion completion)
{
    {
        const std::lock_guard lock(m_Mutex);
        m_Finished.push_back(std::move(completion));
    }
    // By name and without an argument: the event is read by Qt alone. What the job wrote reaches the GUI thread through
    // the queue above, under the mutex.
    QMetaObject::invokeMethod(m_Receiver.get(), "deliver", Qt::QueuedConnection);
}

void ThreadedStorageGateway::deliver_finished()
{
    EJ_PROFILE_ZONE("storage: deliver results");
    while (true)
    {
        EJ_PROFILE_PLOT("storage: jobs waiting", static_cast<double>(this->outstanding()));
        Completion completion;
        {
            const std::lock_guard lock(m_Mutex);
            if (m_Finished.empty())
            {
                return;
            }
            completion = std::move(m_Finished.front());
            m_Finished.pop_front();
        }
        if (completion)
        {
            completion();
        }
        {
            const std::lock_guard lock(m_Mutex);
            --m_Outstanding;
        }
        m_Idle.notify_all();
    }
}

} // namespace ej::viewmodel

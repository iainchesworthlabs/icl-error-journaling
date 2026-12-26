// SPDX-License-Identifier: GPL-3.0-or-later
#include "viewmodel/same_thread_storage_gateway.hpp"

#include "viewmodel/delivery_receiver.hpp"

#include <QMetaObject>
#include <QObject>
#include <exception>

namespace ej::viewmodel
{

SameThreadStorageGateway::SameThreadStorageGateway(StorageFactory factory)
    : m_Resources(factory()), m_Receiver(std::make_unique<DeliveryReceiver>([this] { run_next(); }))
{
    if (!m_Resources) [[unlikely]]
    {
        // A broken invariant of the composition root, not a condition to recover from.
        std::terminate();
    }
}

SameThreadStorageGateway::~SameThreadStorageGateway()
{
    m_Receiver.reset();
    while (!m_Queue.empty())
    {
        Job job = std::move(m_Queue.front());
        m_Queue.pop_front();
        if (job.m_Work)
        {
            job.m_Work(m_Resources->context());
        }
    }
}

void SameThreadStorageGateway::post(Work work, Completion completion)
{
    m_Queue.push_back(Job{std::move(work), std::move(completion)});
    QMetaObject::invokeMethod(m_Receiver.get(), "deliver", Qt::QueuedConnection);
}

void SameThreadStorageGateway::drain()
{
    while (!m_Queue.empty())
    {
        run_next();
    }
}

std::size_t SameThreadStorageGateway::outstanding() const
{
    return m_Queue.size();
}

void SameThreadStorageGateway::run_next()
{
    // Empty when `drain` has run the job that this call was queued for.
    if (m_Queue.empty())
    {
        return;
    }
    Job job = std::move(m_Queue.front());
    m_Queue.pop_front();
    if (job.m_Work)
    {
        job.m_Work(m_Resources->context());
    }
    if (job.m_Completion)
    {
        job.m_Completion();
    }
}

} // namespace ej::viewmodel

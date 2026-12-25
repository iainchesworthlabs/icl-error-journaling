// SPDX-License-Identifier: GPL-3.0-or-later
#include "error_journaling/store_lock.hpp"

#include "platform/durable_sync.hpp"
#include "platform/file_lock.hpp"

#include <utility>

namespace ej
{

struct StoreLock::Held
{
    platform::FilePtr m_File;
};

StoreLock::StoreLock(std::unique_ptr<Held> held) : m_Held(std::move(held)) {}
StoreLock::StoreLock(StoreLock&&) noexcept = default;
StoreLock& StoreLock::operator=(StoreLock&&) noexcept = default;
StoreLock::~StoreLock() = default;

Result<StoreLock, StorageError> StoreLock::take(const StorageLocation& location)
{
    if (auto made = location.create_directories(); !made)
    {
        return fail(made.error());
    }
    auto file = platform::open_for_append(location.lock_path());
    if (!file)
    {
        return fail(file.error());
    }
    if (auto locked = platform::lock_exclusive(file->get()); !locked)
    {
        return fail(locked.error());
    }
    return StoreLock(std::make_unique<Held>(Held{std::move(*file)}));
}

} // namespace ej

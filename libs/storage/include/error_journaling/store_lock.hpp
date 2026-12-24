// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "error_journaling/result.hpp"
#include "error_journaling/storage_error.hpp"
#include "error_journaling/storage_location.hpp"

#include <memory>

namespace ej
{

/// Holds a store for one running application. It is taken before recovery, which changes files that a second copy may
/// have open. The lock is the operating system's, so it ends with the process however the process ends, and a file left
/// behind by a crash holds nothing.
class StoreLock
{
public:
    /// Creates the folder of the store if it is missing and takes the lock, without waiting. `LOCKED` when another
    /// copy holds it; any other error means that the lock file could not be made.
    [[nodiscard]] static Result<StoreLock, StorageError> take(const StorageLocation& location);

    StoreLock(StoreLock&&) noexcept;
    StoreLock& operator=(StoreLock&&) noexcept;
    ~StoreLock();

private:
    struct Held;
    explicit StoreLock(std::unique_ptr<Held> held);

    std::unique_ptr<Held> m_Held;
};

} // namespace ej

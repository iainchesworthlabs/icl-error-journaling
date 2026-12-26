// SPDX-License-Identifier: GPL-3.0-or-later
#include "storage_thread.hpp"

#include "viewmodel/same_thread_storage_gateway.hpp"

#include <utility>

namespace ej::app
{

std::unique_ptr<ej::viewmodel::StorageGateway> make_storage_gateway(ej::viewmodel::StorageFactory factory)
{
    return std::make_unique<ej::viewmodel::SameThreadStorageGateway>(std::move(factory));
}

} // namespace ej::app

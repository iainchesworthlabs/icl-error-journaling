// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "viewmodel/storage_gateway.hpp"

#include <memory>

namespace ej::app
{

/// The gateway that runs the storage of this platform: on a thread of its own, or in a browser on the only thread there
/// is. The files of `src/platform/default/` and `src/platform/wasm/` each define it.
[[nodiscard]] std::unique_ptr<ej::viewmodel::StorageGateway>
make_storage_gateway(ej::viewmodel::StorageFactory factory);

} // namespace ej::app

// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "error_journaling/document_picker.hpp"
#include "error_journaling/share.hpp"

#include <memory>

namespace ej::app
{

/// A shared file (the setup) goes to the downloads of the browser. Text is not shared: the interface copies it.
[[nodiscard]] std::unique_ptr<ej::bridge::Share> make_browser_share();

/// The file dialog of the browser. The file it gives is copied into the memory of the page.
[[nodiscard]] std::unique_ptr<ej::bridge::DocumentPicker> make_browser_document_picker();

} // namespace ej::app

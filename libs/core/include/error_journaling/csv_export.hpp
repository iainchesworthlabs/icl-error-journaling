// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "error_journaling/export_renderer.hpp"
#include "error_journaling/log.hpp"
#include "error_journaling/result.hpp"

#include <string>
#include <string_view>

namespace ej
{

/// One value as a CSV cell (RFC 4180): quoted when it holds a comma, a quote or a line break. A value that a
/// spreadsheet would run as a formula (it starts with = + - @, a tab or a carriage return) gets an apostrophe in front.
[[nodiscard]] std::string csv_cell(std::string_view value);

/// The start of a CSV file: a UTF-8 byte-order mark, which Excel needs to read names with accents, and the row of
/// column names.
[[nodiscard]] std::string csv_header();

/// One row for each live entry of a log, in time order, each ending in CR LF; empty for a log with no entries. A file
/// of several days is `csv_header()` and then the rows of each log. The time is 24-hour with seconds whatever the time
/// format of the context, and the names of people follow its name level. On an error nothing is returned.
[[nodiscard]] Result<std::string, RenderError> render_csv_rows(const Log& log, const ExportContext& context);

} // namespace ej

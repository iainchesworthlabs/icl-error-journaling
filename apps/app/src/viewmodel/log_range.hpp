// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "error_journaling/ids.hpp"
#include "error_journaling/stored_log.hpp"
#include "viewmodel/environment.hpp"
#include "viewmodel/storage_gateway.hpp"

#include <QString>
#include <chrono>
#include <functional>
#include <memory>
#include <vector>

/// What the pages that read several days have in common (Error counts and Export as CSV): the date today, the words for
/// a range of dates, and a reader that has one log in memory at a time.
namespace ej::viewmodel
{

/// The date where the device is now.
[[nodiscard]] std::chrono::year_month_day local_today(const Environment& environment);

/// "7 Nov 2026"; empty for a date that does not exist.
[[nodiscard]] QString full_date_text(std::chrono::year_month_day date);

/// "1 to 7 Nov 2026", "9 Oct to 7 Nov 2026", "30 Dec 2025 to 5 Jan 2026", or one date when both are the same.
[[nodiscard]] QString date_range_text(std::chrono::year_month_day from, std::chrono::year_month_day to);

/// Reads logs from the store in the order given, each with a job of its own, so that a tap on a tile is saved between
/// two of them. GUI thread only. The gateway must outlive the reader.
class LogRangeReader
{
public:
    /// One log, on the GUI thread. It is dropped when the function returns. False ends the read as a failure.
    using LogArrived = std::function<bool(const StoredLog&)>;
    using Finished = std::function<void(bool ok)>;

    explicit LogRangeReader(StorageGateway& gateway) : m_Gateway(gateway) {}

    /// Starts a read; one that is under way is cancelled. A log that has been deleted in the meantime is left out.
    /// `finished` is called once, unless the read is cancelled. With no logs it is called before this function returns.
    void read(std::vector<LogId> logs, LogArrived arrived, Finished finished);

    /// Neither function of the read under way is called again.
    void cancel();

private:
    struct Run;

    static void next(const std::shared_ptr<Run>& run);

    StorageGateway& m_Gateway;
    std::shared_ptr<Run> m_Run;
};

} // namespace ej::viewmodel

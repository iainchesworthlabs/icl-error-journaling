// SPDX-License-Identifier: GPL-3.0-or-later
#include "desktop/session_end.hpp"

#include <fcntl.h>
#include <unistd.h>

#include <QSocketNotifier>
#include <array>
#include <cerrno>
#include <csignal>
#include <utility>

namespace ej::desktop
{

namespace
{

constexpr std::array SIGNALS{SIGTERM, SIGINT, SIGHUP};

// A signal handler may do almost nothing, so it writes one byte to a pipe and the event loop reads it. The handler is a
// plain function, so the end it writes to is here.
volatile std::sig_atomic_t write_end = -1;

extern "C" void on_end_signal(int /*signal*/)
{
    const int saved = errno;
    const char byte = 1;
    // A full pipe already has a byte in it, which is all that is needed.
    [[maybe_unused]] const auto written = ::write(static_cast<int>(write_end), &byte, 1);
    errno = saved;
}

} // namespace

struct EndSignals::Handlers
{
    std::array<int, 2> m_Pipe{-1, -1};
    std::array<struct sigaction, SIGNALS.size()> m_Before{};
    std::unique_ptr<QSocketNotifier> m_Notifier;
};

EndSignals::EndSignals(std::function<void()> ended)
{
    auto handlers = std::make_unique<Handlers>();
    if (::pipe(handlers->m_Pipe.data()) != 0)
    {
        return; // The signals keep their usual effect, which is to end the program.
    }
    for (const int end : handlers->m_Pipe)
    {
        ::fcntl(end, F_SETFD, FD_CLOEXEC);
        ::fcntl(end, F_SETFL, O_NONBLOCK);
    }
    handlers->m_Notifier = std::make_unique<QSocketNotifier>(handlers->m_Pipe[0], QSocketNotifier::Read);
    QObject::connect(handlers->m_Notifier.get(), &QSocketNotifier::activated, handlers->m_Notifier.get(),
                     [read_end = handlers->m_Pipe[0], ended = std::move(ended)]
                     {
                         std::array<char, 16> bytes{};
                         while (::read(read_end, bytes.data(), bytes.size()) > 0)
                         {
                         }
                         ended();
                     });
    write_end = handlers->m_Pipe[1];
    struct sigaction action{};
    action.sa_handler = &on_end_signal;
    action.sa_flags = SA_RESTART;
    sigemptyset(&action.sa_mask); // A macro on the Mac, so without the colons.
    for (std::size_t i = 0; i < SIGNALS.size(); ++i)
    {
        ::sigaction(SIGNALS[i], nullptr, &handlers->m_Before[i]);
        // A signal that is ignored stays ignored: nohup does that with SIGHUP.
        if (handlers->m_Before[i].sa_handler != SIG_IGN)
        {
            ::sigaction(SIGNALS[i], &action, nullptr);
        }
    }
    m_Handlers = std::move(handlers);
}

EndSignals::~EndSignals()
{
    if (!m_Handlers)
    {
        return;
    }
    for (std::size_t i = 0; i < SIGNALS.size(); ++i)
    {
        ::sigaction(SIGNALS[i], &m_Handlers->m_Before[i], nullptr);
    }
    write_end = -1;
    m_Handlers->m_Notifier.reset();
    ::close(m_Handlers->m_Pipe[0]);
    ::close(m_Handlers->m_Pipe[1]);
}

} // namespace ej::desktop

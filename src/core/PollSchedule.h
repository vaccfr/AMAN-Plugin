//
// When the worker thread talks to the API. No EuroScope, no HTTP: only the clock.
//

#ifndef AMAN_PLUGIN_POLLSCHEDULE_H
#define AMAN_PLUGIN_POLLSCHEDULE_H

#include <chrono>
#include <optional>

namespace amanplugin
{

/// Decides when the command polls and the airport list are due. Worker thread only.
///
/// The polls run at full pace only while there may be something to hear about: an
/// airport is live on the server, or this instance is feeding one. The rest of the
/// time they only watch for a session to start, which does not need 5 seconds.
class PollSchedule
{
public:
    using Clock = std::chrono::steady_clock;

    static constexpr auto ACTIVE_POLL = std::chrono::seconds(5);
    static constexpr auto IDLE_POLL = std::chrono::seconds(30);
    static constexpr auto CONFIG_REFRESH = std::chrono::hours(1);
    static constexpr auto CONFIG_RETRY = std::chrono::seconds(60);

    /// @p network is the effective connection type. A change of it is due at once:
    /// what was learnt from the previous server says nothing about this one.
    bool PollDue(Clock::time_point now, int network, bool feeding) const
    {
        if (!lastPoll_ || network != network_) return true;
        return now - *lastPoll_ >= (feeding || anyLive_ ? ACTIVE_POLL : IDLE_POLL);
    }

    void Polled(Clock::time_point now, int network)
    {
        if (network != network_) anyLive_ = false;
        network_ = network;
        lastPoll_ = now;
    }

    /// Whether the server listed any live airport. Left alone on a 304 or a failed
    /// poll: neither says anything new.
    void SetAnyLive(bool anyLive) { anyLive_ = anyLive; }

    bool ConfigDue(Clock::time_point now) const { return !nextConfig_ || now >= *nextConfig_; }

    /// A list that did not load completely is asked for again soon: without it no
    /// airport can be tracked, and an hour would be the whole session.
    void ConfigRefreshed(Clock::time_point now, bool complete)
    {
        nextConfig_ = now;
        *nextConfig_ += complete ? Clock::duration(CONFIG_REFRESH) : Clock::duration(CONFIG_RETRY);
    }

private:
    std::optional<Clock::time_point> lastPoll_;
    std::optional<Clock::time_point> nextConfig_;
    int network_ = 0;
    bool anyLive_ = false;
};

} // namespace amanplugin

#endif //AMAN_PLUGIN_POLLSCHEDULE_H

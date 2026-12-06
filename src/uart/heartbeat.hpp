#pragma once

#include "protocol.hpp"
#include <chrono>
#include <atomic>
#include <functional>
#include <thread>
#include <mutex>
#include <condition_variable>

namespace void_link::uart {

class HeartbeatManager {
public:
    using SendPingCallback = std::function<bool()>;
    using TimeoutCallback = std::function<void()>;
    using ShutdownCallback = std::function<void()>;

    HeartbeatManager(int interval_seconds = 2, int timeout_seconds = 1, int max_misses = 3);
    ~HeartbeatManager();

    void start(SendPingCallback send_ping, TimeoutCallback on_timeout, ShutdownCallback on_shutdown);
    void stop();

    void on_pong_received();
    void on_ready_received();
    void on_shutdown_done_received();

    bool is_active() const { return active_.load(); }
    int missed_pongs() const { return missed_pongs_.load(); }

private:
    void heartbeat_thread();

    int interval_seconds_;
    int timeout_seconds_;
    int max_misses_;

    std::atomic<bool> running_{false};
    std::atomic<bool> active_{false};
    std::atomic<int> missed_pongs_{0};
    std::atomic<bool> shutdown_requested_{false};

    SendPingCallback send_ping_;
    TimeoutCallback on_timeout_;
    ShutdownCallback on_shutdown_;

    std::thread heartbeat_thread_;
    std::mutex mutex_;
    std::condition_variable cv_;
};

} // namespace void_link::uart
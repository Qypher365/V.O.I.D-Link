#pragma once

#include <chrono>
#include <atomic>
#include <functional>
#include <thread>
#include <mutex>
#include <condition_variable>

namespace void_link::power {

class PowerManager {
public:
    using ShutdownCallback = std::function<void()>;
    using StatusCallback = std::function<void(const std::string&)>;

    struct Config {
        int inactivity_timeout_seconds = 300;  // 5 minutes
        int shutdown_grace_period_seconds = 3;
        int boot_timeout_seconds = 60;
        int heartbeat_interval_seconds = 2;
        int heartbeat_timeout_seconds = 1;
        int max_missed_heartbeats = 3;
    };

    explicit PowerManager(const Config& config);
    ~PowerManager();

    // Start power management
    bool start(ShutdownCallback shutdown_cb, StatusCallback status_cb);

    // Stop power management
    void stop();

    // Notify activity (PTT press, voice detected, etc.)
    void notify_activity();

    // Notify READY received from AI application
    void notify_ready();

    // Notify SHUTDOWN_DONE received
    void notify_shutdown_done();

    // Request shutdown
    void request_shutdown();

    // Get current state
    enum class State {
        STARTING,
        RUNNING,
        INACTIVE,
        SHUTTING_DOWN,
        SHUTDOWN_COMPLETE,
        ERROR
    };
    State get_state() const { return state_.load(); }

    // Configuration
    void set_inactivity_timeout(std::chrono::seconds timeout) { config_.inactivity_timeout_seconds = timeout.count(); }

private:
    void power_thread();

    Config config_;
    std::atomic<State> state_{State::STARTING};
    std::atomic<bool> running_{false};
    std::atomic<bool> ready_received_{false};
    std::atomic<int> missed_heartbeats_{0};
    std::atomic<bool> shutdown_requested_{false};
    std::atomic<bool> shutdown_done_received_{false};

    std::chrono::steady_clock::time_point last_activity_;
    std::chrono::steady_clock::time_point boot_start_;

    ShutdownCallback shutdown_callback_;
    StatusCallback status_callback_;

    std::thread power_thread_;
    std::mutex mutex_;
    std::condition_variable cv_;
};

} // namespace void_link::power
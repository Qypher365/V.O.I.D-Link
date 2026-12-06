#include "heartbeat.hpp"
#include <chrono>
#include <iostream>

namespace void_link::uart {

HeartbeatManager::HeartbeatManager(int interval_seconds, int timeout_seconds, int max_misses)
    : interval_seconds_(interval_seconds)
    , timeout_seconds_(timeout_seconds)
    , max_misses_(max_misses) {}

HeartbeatManager::~HeartbeatManager() {
    stop();
}

void HeartbeatManager::start(SendPingCallback send_ping, TimeoutCallback on_timeout, ShutdownCallback on_shutdown) {
    if (running_.load()) {
        return;
    }

    send_ping_ = std::move(send_ping);
    on_timeout_ = std::move(on_timeout);
    on_shutdown_ = std::move(on_shutdown);

    running_ = true;
    active_ = true;
    missed_pongs_ = 0;
    shutdown_requested_ = false;

    heartbeat_thread_ = std::thread(&HeartbeatManager::heartbeat_thread, this);
}

void HeartbeatManager::stop() {
    if (!running_.load()) {
        return;
    }

    running_ = false;
    cv_.notify_all();

    if (heartbeat_thread_.joinable()) {
        heartbeat_thread_.join();
    }
}

void HeartbeatManager::on_pong_received() {
    if (active_.load()) {
        missed_pongs_ = 0;
    }
}

void HeartbeatManager::on_ready_received() {
    if (!active_.load()) {
        active_ = true;
        missed_pongs_ = 0;
    }
}

void HeartbeatManager::on_shutdown_done_received() {
    shutdown_requested_ = true;
    active_ = false;
    cv_.notify_all();
}

void HeartbeatManager::heartbeat_thread() {
    auto next_ping_time = std::chrono::steady_clock::now();

    while (running_.load()) {
        std::unique_lock<std::mutex> lock(mutex_);

        if (shutdown_requested_.load()) {
            break;
        }

        auto now = std::chrono::steady_clock::now();
        if (now >= next_ping_time && active_.load()) {
            // Send PING
            bool sent = false;
            if (send_ping_) {
                sent = send_ping_();
            }

            if (sent) {
                missed_pongs_++;
                if (missed_pongs_ >= max_misses_) {
                    // Max missed PONGs reached - trigger timeout
                    lock.unlock();
                    if (on_timeout_) {
                        on_timeout_();
                    }
                    // Request shutdown
                    shutdown_requested_ = true;
                    if (on_shutdown_) {
                        on_shutdown_();
                    }
                    break;
                }
            }

            next_ping_time = now + std::chrono::seconds(interval_seconds_);
        }

        // Wait until next ping time or shutdown
        cv_.wait_until(lock, next_ping_time, [this] {
            return !running_.load() || shutdown_requested_.load();
        });
    }
}

} // namespace void_link::uart
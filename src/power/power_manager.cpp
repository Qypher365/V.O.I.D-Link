#include "power_manager.hpp"
#include <chrono>
#include <iostream>

namespace void_link::power {

PowerManager::PowerManager(const Config& config) : config_(config) {
    last_activity_ = std::chrono::steady_clock::now();
    boot_start_ = std::chrono::steady_clock::now();
}

PowerManager::~PowerManager() {
    stop();
}

bool PowerManager::start(ShutdownCallback shutdown_cb, StatusCallback status_cb) {
    if (running_.load()) {
        return true;
    }

    shutdown_callback_ = std::move(shutdown_cb);
    status_callback_ = std::move(status_cb);

    running_ = true;
    state_ = State::STARTING;
    boot_start_ = std::chrono::steady_clock::now();
    ready_received_ = false;
    missed_heartbeats_ = 0;
    shutdown_requested_ = false;
    shutdown_done_received_ = false;

    power_thread_ = std::thread(&PowerManager::power_thread, this);

    if (status_callback_) {
        status_callback_("Power manager started");
    }

    return true;
}

void PowerManager::stop() {
    if (!running_.load()) {
        return;
    }

    running_ = false;
    cv_.notify_all();

    if (power_thread_.joinable()) {
        power_thread_.join();
    }
}

void PowerManager::notify_activity() {
    last_activity_ = std::chrono::steady_clock::now();
    if (state_ == State::INACTIVE) {
        state_ = State::RUNNING;
        if (status_callback_) {
            status_callback_("Activity detected, resuming");
        }
    }
    cv_.notify_one();
}

void PowerManager::notify_ready() {
    ready_received_ = true;
    if (state_ == State::STARTING) {
        state_ = State::RUNNING;
        if (status_callback_) {
            status_callback_("AI application ready");
        }
    }
    cv_.notify_one();
}

void PowerManager::notify_shutdown_done() {
    shutdown_done_received_ = true;
    state_ = State::SHUTDOWN_COMPLETE;
    if (status_callback_) {
        status_callback_("Shutdown complete");
    }
    cv_.notify_one();
}

void PowerManager::request_shutdown() {
    shutdown_requested_ = true;
    if (state_ == State::RUNNING || state_ == State::INACTIVE) {
        state_ = State::SHUTTING_DOWN;
        if (status_callback_) {
            status_callback_("Shutdown requested");
        }
    }
    cv_.notify_one();
}

void PowerManager::power_thread() {
    while (running_.load()) {
        std::unique_lock<std::mutex> lock(mutex_);
        auto now = std::chrono::steady_clock::now();

        switch (state_.load()) {
            case State::STARTING: {
                // Wait for READY or boot timeout
                auto boot_elapsed = std::chrono::duration_cast<std::chrono::seconds>(now - boot_start_).count();
                if (boot_elapsed >= config_.boot_timeout_seconds) {
                    state_ = State::ERROR;
                    if (status_callback_) {
                        status_callback_("Boot timeout - READY not received");
                    }
                    if (shutdown_callback_) {
                        shutdown_callback_();
                    }
                }
                break;
            }

            case State::RUNNING: {
                // Check inactivity timeout
                auto inactive_elapsed = std::chrono::duration_cast<std::chrono::seconds>(now - last_activity_).count();
                if (inactive_elapsed >= config_.inactivity_timeout_seconds) {
                    state_ = State::INACTIVE;
                    if (status_callback_) {
                        status_callback_("Inactivity timeout, entering standby");
                    }
                }
                break;
            }

            case State::INACTIVE: {
                // In standby, wait for activity or shutdown
                break;
            }

            case State::SHUTTING_DOWN: {
                // Wait for SHUTDOWN_DONE or grace period timeout
                if (shutdown_done_received_.load()) {
                    state_ = State::SHUTDOWN_COMPLETE;
                } else {
                    auto grace_elapsed = std::chrono::duration_cast<std::chrono::seconds>(now - last_activity_).count();
                    if (grace_elapsed >= config_.shutdown_grace_period_seconds) {
                        state_ = State::SHUTDOWN_COMPLETE;
                        if (status_callback_) {
                            status_callback_("Shutdown grace period expired");
                        }
                    }
                }
                break;
            }

            case State::SHUTDOWN_COMPLETE: {
                if (shutdown_callback_) {
                    shutdown_callback_();
                }
                // Wait for external power cut
                break;
            }

            case State::ERROR: {
                // Error state, wait for reset
                break;
            }
        }

        // Wait for next check or notification
        cv_.wait_for(lock, std::chrono::seconds(1), [this] {
            return !running_.load();
        });
    }
}

} // namespace void_link::power
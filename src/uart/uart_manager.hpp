#pragma once

#include "protocol.hpp"
#include "frame_parser.hpp"
#include <string>
#include <thread>
#include <atomic>
#include <mutex>
#include <condition_variable>
#include <queue>
#include <functional>
#include <chrono>
#include <optional>
#include <termios.h>
#include <fcntl.h>
#include <unistd.h>

namespace void_link::uart {

class UartManager {
public:
    using FrameCallback = std::function<void(const Frame&)>;
    using StatusCallback = std::function<void(bool connected, const std::string& message)>;

    explicit UartManager(const std::string& device, int baud_rate);
    ~UartManager();

    // Non-copyable, movable
    UartManager(const UartManager&) = delete;
    UartManager& operator=(const UartManager&) = delete;
    UartManager(UartManager&&) = default;
    UartManager& operator=(UartManager&&) = default;

    // Start/stop the UART communication
    bool start();
    void stop();

    // Send a frame
    bool send_frame(const Frame& frame);
    bool send_raw(const std::vector<uint8_t>& data);

    // Set callbacks
    void set_frame_callback(FrameCallback cb);
    void set_status_callback(StatusCallback cb);

    // Check if connected
    bool is_connected() const { return connected_.load(); }

    // Get file descriptor (for integration with event loops)
    int get_fd() const { return fd_; }

    // Statistics
    size_t frames_sent() const { return frames_sent_; }
    size_t frames_received() const { return frames_received_; }
    size_t write_errors() const { return write_errors_; }
    size_t read_errors() const { return read_errors_; }

private:
    // Serial port configuration
    bool configure_port();

    // Reader thread
    void reader_thread();

    // Writer thread
    void writer_thread();

    // Process outgoing frame queue
    void process_write_queue();

    std::string device_;
    int baud_rate_;
    int fd_ = -1;

    std::atomic<bool> running_{false};
    std::atomic<bool> connected_{false};

    std::thread reader_thread_;
    std::thread writer_thread_;

    FrameParser frame_parser_;

    FrameCallback frame_callback_;
    StatusCallback status_callback_;

    // Write queue
    std::mutex write_mutex_;
    std::condition_variable write_cv_;
    std::queue<std::vector<uint8_t>> write_queue_;

    // Statistics
    std::atomic<size_t> frames_sent_{0};
    std::atomic<size_t> frames_received_{0};
    std::atomic<size_t> write_errors_{0};
    std::atomic<size_t> read_errors_{0};

    // Termios settings backup
    termios old_tio_;
    bool tio_saved_ = false;
};

// Helper to convert baud rate to termios constant
int baud_rate_to_constant(int baud_rate);

} // namespace void_link::uart
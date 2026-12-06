#include "uart_manager.hpp"
#include <cstring>
#include <iostream>
#include <sys/ioctl.h>
#include <sys/select.h>
#include <errno.h>

namespace void_link::uart {

UartManager::UartManager(const std::string& device, int baud_rate)
    : device_(device), baud_rate_(baud_rate) {
    frame_parser_.set_frame_callback([this](const Frame& frame) {
        frames_received_++;
        if (frame_callback_) {
            frame_callback_(frame);
        }
    });
    frame_parser_.set_error_callback([this](const std::string& error) {
        if (status_callback_) {
            status_callback_(true, "Frame error: " + error);
        }
    });
}

UartManager::~UartManager() {
    stop();
    if (fd_ >= 0 && tio_saved_) {
        tcsetattr(fd_, TCSANOW, &old_tio_);
    }
    if (fd_ >= 0) {
        close(fd_);
    }
}

bool UartManager::configure_port() {
    // Open the serial port
    fd_ = open(device_.c_str(), O_RDWR | O_NOCTTY | O_NONBLOCK);
    if (fd_ < 0) {
        if (status_callback_) {
            status_callback_(false, "Failed to open " + device_ + ": " + strerror(errno));
        }
        return false;
    }

    // Save old settings
    if (tcgetattr(fd_, &old_tio_) == 0) {
        tio_saved_ = true;
    }

    struct termios new_tio{};
    memset(&new_tio, 0, sizeof(new_tio));

    // Baud rate
    speed_t speed = baud_rate_to_constant(baud_rate_);
    cfsetospeed(&new_tio, speed);
    cfsetispeed(&new_tio, speed);

    // 8N1
    new_tio.c_cflag = CS8 | CLOCAL | CREAD;
    new_tio.c_iflag = IGNPAR;
    new_tio.c_oflag = 0;
    new_tio.c_lflag = 0;

    // Non-canonical mode, no echo
    new_tio.c_cc[VMIN] = 0;
    new_tio.c_cc[VTIME] = 1;  // 0.1s timeout

    tcflush(fd_, TCIOFLUSH);
    if (tcsetattr(fd_, TCSANOW, &new_tio) != 0) {
        if (status_callback_) {
            status_callback_(false, "Failed to set port attributes: " + std::string(strerror(errno)));
        }
        close(fd_);
        fd_ = -1;
        return false;
    }

    // Set non-blocking
    int flags = fcntl(fd_, F_GETFL, 0);
    fcntl(fd_, F_SETFL, flags | O_NONBLOCK);

    return true;
}

int baud_rate_to_constant(int baud_rate) {
    switch (baud_rate) {
        case 9600: return B9600;
        case 19200: return B19200;
        case 38400: return B38400;
        case 57600: return B57600;
        case 115200: return B115200;
        case 230400: return B230400;
        case 460800: return B460800;
        case 921600: return B921600;
        default: return B921600;
    }
}

bool UartManager::start() {
    if (running_.load()) {
        return true;
    }

    if (!configure_port()) {
        return false;
    }

    running_ = true;
    connected_ = true;

    if (status_callback_) {
        status_callback_(true, "Connected to " + device_ + " at " + std::to_string(baud_rate_) + " baud");
    }

    reader_thread_ = std::thread(&UartManager::reader_thread, this);
    writer_thread_ = std::thread(&UartManager::writer_thread, this);

    return true;
}

void UartManager::stop() {
    if (!running_.load()) {
        return;
    }

    running_ = false;
    connected_ = false;

    // Wake up writer thread
    write_cv_.notify_all();

    if (reader_thread_.joinable()) {
        reader_thread_.join();
    }
    if (writer_thread_.joinable()) {
        writer_thread_.join();
    }

    if (fd_ >= 0) {
        if (tio_saved_) {
            tcsetattr(fd_, TCSANOW, &old_tio_);
        }
        close(fd_);
        fd_ = -1;
    }

    if (status_callback_) {
        status_callback_(false, "Disconnected from " + device_);
    }
}

void UartManager::reader_thread() {
    std::vector<uint8_t> buffer(4096);

    while (running_.load()) {
        fd_set read_fds;
        FD_ZERO(&read_fds);
        FD_SET(fd_, &read_fds);

        struct timeval timeout;
        timeout.tv_sec = 0;
        timeout.tv_usec = 100000;  // 100ms

        int ret = select(fd_ + 1, &read_fds, nullptr, nullptr, &timeout);
        if (ret < 0) {
            if (errno == EINTR) continue;
            read_errors_++;
            if (status_callback_) {
                status_callback_(false, "Select error: " + std::string(strerror(errno)));
            }
            break;
        }

        if (ret == 0) {
            continue; // Timeout
        }

        if (FD_ISSET(fd_, &read_fds)) {
            ssize_t bytes_read = read(fd_, buffer.data(), buffer.size());
            if (bytes_read > 0) {
                frame_parser_.feed(buffer.data(), static_cast<size_t>(bytes_read));
            } else if (bytes_read < 0) {
                if (errno != EAGAIN && errno != EWOULDBLOCK) {
                    read_errors_++;
                    if (status_callback_) {
                        status_callback_(false, "Read error: " + std::string(strerror(errno)));
                    }
                    break;
                }
            } else {
                // EOF - connection closed
                if (status_callback_) {
                    status_callback_(false, "Connection closed by remote");
                }
                break;
            }
        }
    }

    connected_ = false;
}

void UartManager::writer_thread() {
    while (running_.load()) {
        std::vector<uint8_t> frame_data;

        {
            std::unique_lock<std::mutex> lock(write_mutex_);
            write_cv_.wait_for(lock, std::chrono::milliseconds(100), [this] {
                return !write_queue_.empty() || !running_.load();
            });

            if (!running_.load() && write_queue_.empty()) {
                break;
            }

            if (!write_queue_.empty()) {
                frame_data = std::move(write_queue_.front());
                write_queue_.pop();
            }
        }

        if (!frame_data.empty()) {
            size_t total_written = 0;
            while (total_written < frame_data.size() && running_.load()) {
                ssize_t written = write(fd_, frame_data.data() + total_written,
                                        frame_data.size() - total_written);
                if (written > 0) {
                    total_written += written;
                } else if (written < 0) {
                    if (errno == EAGAIN || errno == EWOULDBLOCK) {
                        // Wait a bit and retry
                        usleep(1000);
                        continue;
                    }
                    write_errors_++;
                    if (status_callback_) {
                        status_callback_(true, "Write error: " + std::string(strerror(errno)));
                    }
                    break;
                }
            }

            if (total_written == frame_data.size()) {
                frames_sent_++;
            }
        }
    }
}

void UartManager::process_write_queue() {
    // This is called from writer_thread
    // Actual processing happens in writer_thread loop
}

bool UartManager::send_frame(const Frame& frame) {
    auto data = FrameBuilder::build(frame.type, frame.sequence, frame.payload);
    return send_raw(data);
}

bool UartManager::send_raw(const std::vector<uint8_t>& data) {
    if (!connected_.load() || !running_.load()) {
        return false;
    }

    {
        std::lock_guard<std::mutex> lock(write_mutex_);
        write_queue_.push(data);
    }
    write_cv_.notify_one();
    return true;
}

void UartManager::set_frame_callback(FrameCallback cb) {
    frame_callback_ = std::move(cb);
}

void UartManager::set_status_callback(StatusCallback cb) {
    status_callback_ = std::move(cb);
}

} // namespace void_link::uart
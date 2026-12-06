#pragma once

#include <vector>
#include <array>
#include <cstdint>
#include <mutex>
#include <condition_variable>
#include <atomic>
#include <cstddef>
#include <optional>

namespace void_link::audio {

class PcmBuffer {
public:
    explicit PcmBuffer(size_t capacity_bytes);
    ~PcmBuffer() = default;

    // Non-copyable, movable
    PcmBuffer(const PcmBuffer&) = delete;
    PcmBuffer& operator=(const PcmBuffer&) = delete;
    PcmBuffer(PcmBuffer&&) = default;
    PcmBuffer& operator=(PcmBuffer&&) = default;

    // Write PCM data (blocks if full and blocking=true)
    // Returns number of bytes written
    size_t write(const int16_t* data, size_t samples, bool blocking = true);
    size_t write(const std::vector<int16_t>& data, bool blocking = true);

    // Read PCM data (blocks if empty and blocking=true)
    // Returns number of samples read
    size_t read(int16_t* data, size_t max_samples, bool blocking = true);
    size_t read(std::vector<int16_t>& data, size_t max_samples, bool blocking = true);

    // Non-blocking read/write
    size_t try_write(const int16_t* data, size_t samples);
    size_t try_read(int16_t* data, size_t max_samples);

    // Buffer status
    size_t available_samples() const;
    size_t free_samples() const;
    size_t capacity_samples() const;
    bool empty() const;
    bool full() const;
    float fill_ratio() const;

    // Clear buffer
    void clear();

    // Signal end of stream (for graceful shutdown)
    void set_eof(bool eof = true);
    bool is_eof() const;

    // Wait for data or space (with timeout)
    bool wait_for_data(std::chrono::milliseconds timeout);
    bool wait_for_space(std::chrono::milliseconds timeout);

private:
    std::vector<int16_t> buffer_;
    size_t capacity_samples_;
    std::atomic<size_t> read_pos_{0};
    std::atomic<size_t> write_pos_{0};
    std::atomic<bool> eof_{false};

    mutable std::mutex mutex_;
    std::condition_variable data_cv_;
    std::condition_variable space_cv_;
};

// Fixed-size frame buffer for UART frames (512 bytes = 256 samples at 16-bit)
class FrameBuffer {
public:
    static constexpr size_t FRAME_SIZE_BYTES = 512;
    static constexpr size_t FRAME_SIZE_SAMPLES = 256;

    FrameBuffer() = default;

    bool write_frame(const int16_t* data);
    bool read_frame(int16_t* data) const;
    bool write_frame(const std::vector<uint8_t>& data);
    bool read_frame(std::vector<uint8_t>& data) const;

    void clear() { std::fill(data_.begin(), data_.end(), 0); }

private:
    std::array<int16_t, FRAME_SIZE_SAMPLES> data_;
};

} // namespace void_link::audio
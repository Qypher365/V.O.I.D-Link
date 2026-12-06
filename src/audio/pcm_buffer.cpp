#include "pcm_buffer.hpp"
#include <algorithm>
#include <chrono>

namespace void_link::audio {

bool running_ = true; // Global flag for buffer blocking if needed

PcmBuffer::PcmBuffer(size_t capacity_bytes)
    : capacity_samples_(capacity_bytes / sizeof(int16_t)) {
    buffer_.resize(capacity_samples_);
}

size_t PcmBuffer::write(const int16_t* data, size_t samples, bool blocking) {
    if (samples == 0 || !data) return 0;

    std::unique_lock<std::mutex> lock(mutex_);

    if (blocking) {
        while (free_samples() < samples && !eof_.load() && running_) {
            if (!space_cv_.wait_for(lock, std::chrono::milliseconds(100), [this, samples] {
                return free_samples() >= samples || eof_.load();
            })) {
                continue; // Timeout, check again
            }
        }
    }

    if (eof_.load() && free_samples() < samples) {
        return 0; // EOF and not enough space
    }

    size_t written = 0;
    while (written < samples && free_samples() > 0) {
        size_t wp = write_pos_.load();
        buffer_[wp] = data[written];
        write_pos_ = (wp + 1) % capacity_samples_;
        written++;
    }

    if (written > 0) {
        data_cv_.notify_one();
    }

    return written;
}

size_t PcmBuffer::write(const std::vector<int16_t>& data, bool blocking) {
    return write(data.data(), data.size(), blocking);
}

size_t PcmBuffer::try_write(const int16_t* data, size_t samples) {
    if (samples == 0 || !data) return 0;

    std::lock_guard<std::mutex> lock(mutex_);

    if (eof_.load() || free_samples() < samples) {
        return 0;
    }

    size_t written = 0;
    while (written < samples && free_samples() > 0) {
        size_t wp = write_pos_.load();
        buffer_[wp] = data[written];
        write_pos_ = (wp + 1) % capacity_samples_;
        written++;
    }

    if (written > 0) {
        data_cv_.notify_one();
    }

    return written;
}

size_t PcmBuffer::read(int16_t* data, size_t max_samples, bool blocking) {
    if (max_samples == 0 || !data) return 0;

    std::unique_lock<std::mutex> lock(mutex_);

    if (blocking) {
        while (available_samples() == 0 && !eof_.load()) {
            if (!data_cv_.wait_for(lock, std::chrono::milliseconds(100), [this] {
                return available_samples() > 0 || eof_.load();
            })) {
                continue; // Timeout, check again
            }
        }
    }

    if (available_samples() == 0) {
        return 0; // EOF or no data
    }

    size_t read_count = 0;
    size_t to_read = std::min(max_samples, available_samples());

    while (read_count < to_read) {
        size_t rp = read_pos_.load();
        data[read_count] = buffer_[rp];
        read_pos_ = (rp + 1) % capacity_samples_;
        read_count++;
    }

    if (read_count > 0) {
        space_cv_.notify_one();
    }

    return read_count;
}

size_t PcmBuffer::read(std::vector<int16_t>& data, size_t max_samples, bool blocking) {
    data.resize(max_samples);
    size_t read_count = read(data.data(), max_samples, blocking);
    data.resize(read_count);
    return read_count;
}

size_t PcmBuffer::try_read(int16_t* data, size_t max_samples) {
    if (max_samples == 0 || !data) return 0;

    std::lock_guard<std::mutex> lock(mutex_);

    if (available_samples() == 0) {
        return 0;
    }

    size_t read_count = 0;
    size_t to_read = std::min(max_samples, available_samples());

    while (read_count < to_read) {
        size_t rp = read_pos_.load();
        data[read_count] = buffer_[rp];
        read_pos_ = (rp + 1) % capacity_samples_;
        read_count++;
    }

    if (read_count > 0) {
        space_cv_.notify_one();
    }

    return read_count;
}

size_t PcmBuffer::available_samples() const {
    size_t wp = write_pos_.load();
    size_t rp = read_pos_.load();
    if (wp >= rp) {
        return wp - rp;
    }
    return capacity_samples_ - (rp - wp);
}

size_t PcmBuffer::free_samples() const {
    return capacity_samples_ - available_samples() - 1; // -1 to distinguish full/empty
}

size_t PcmBuffer::capacity_samples() const {
    return capacity_samples_;
}

bool PcmBuffer::empty() const {
    return available_samples() == 0;
}

bool PcmBuffer::full() const {
    return free_samples() == 0;
}

float PcmBuffer::fill_ratio() const {
    return static_cast<float>(available_samples()) / static_cast<float>(capacity_samples_);
}

void PcmBuffer::clear() {
    std::lock_guard<std::mutex> lock(mutex_);
    read_pos_ = 0;
    write_pos_ = 0;
    eof_ = false;
    data_cv_.notify_all();
    space_cv_.notify_all();
}

void PcmBuffer::set_eof(bool eof) {
    std::lock_guard<std::mutex> lock(mutex_);
    eof_ = eof;
    data_cv_.notify_all();
    space_cv_.notify_all();
}

bool PcmBuffer::is_eof() const {
    return eof_.load();
}

bool PcmBuffer::wait_for_data(std::chrono::milliseconds timeout) {
    std::unique_lock<std::mutex> lock(mutex_);
    return data_cv_.wait_for(lock, timeout, [this] {
        return available_samples() > 0 || eof_.load();
    });
}

bool PcmBuffer::wait_for_space(std::chrono::milliseconds timeout) {
    std::unique_lock<std::mutex> lock(mutex_);
    return space_cv_.wait_for(lock, timeout, [this] {
        return free_samples() > 0 || eof_.load();
    });
}

bool FrameBuffer::write_frame(const int16_t* data) {
    if (!data) return false;
    std::copy(data, data + FRAME_SIZE_SAMPLES, data_.begin());
    return true;
}

bool FrameBuffer::read_frame(int16_t* data) const {
    if (!data) return false;
    std::copy(data_.begin(), data_.end(), data);
    return true;
}

bool FrameBuffer::write_frame(const std::vector<uint8_t>& data) {
    if (data.size() != FRAME_SIZE_BYTES) return false;
    const int16_t* src = reinterpret_cast<const int16_t*>(data.data());
    std::copy(src, src + FRAME_SIZE_SAMPLES, data_.begin());
    return true;
}

bool FrameBuffer::read_frame(std::vector<uint8_t>& data) const {
    data.resize(FRAME_SIZE_BYTES);
    int16_t* dst = reinterpret_cast<int16_t*>(data.data());
    std::copy(data_.begin(), data_.end(), dst);
    return true;
}

} // namespace void_link::audio
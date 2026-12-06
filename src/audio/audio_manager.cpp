#include "audio_manager.hpp"
#include <cmath>
#include <algorithm>

namespace void_link::audio {

AudioManager::AudioManager(const Config& config)
    : config_(config)
    , input_buffer_(static_cast<size_t>(config.sample_rate) * sizeof(int16_t) * config.buffer_duration_seconds)
    , output_buffer_(static_cast<size_t>(config.sample_rate) * sizeof(int16_t) * config.buffer_duration_seconds)
    , vad_enabled_(config.vad_enabled)
    , vad_threshold_(config.vad_threshold) {}

AudioManager::~AudioManager() {
    stop();
}

bool AudioManager::start() {
    if (running_.load()) {
        return true;
    }

    running_ = true;

    // Start output processing thread
    output_thread_ = std::thread(&AudioManager::output_processing_thread, this);

    return true;
}

void AudioManager::stop() {
    if (!running_.load()) {
        return;
    }

    running_ = false;

    // Signal EOF to unblock threads
    input_buffer_.set_eof(true);
    output_buffer_.set_eof(true);

    if (output_thread_.joinable()) {
        output_thread_.join();
    }
}

void AudioManager::on_mic_frame(const std::vector<uint8_t>& frame) {
    if (frame.size() != 512) {
        return; // Invalid frame size
    }

    // Convert bytes to int16_t samples
    const int16_t* samples = reinterpret_cast<const int16_t*>(frame.data());
    size_t num_samples = frame.size() / sizeof(int16_t);  // 256 samples

    // Write to input buffer
    input_buffer_.try_write(samples, num_samples);

    // Process VAD
    if (vad_enabled_.load()) {
        process_vad(samples, num_samples);
    }
}

void AudioManager::on_tts_audio(const int16_t* data, size_t samples) {
    if (!data || samples == 0) return;

    // Write to output buffer for playback
    output_buffer_.try_write(data, samples);
}

void AudioManager::output_processing_thread() {
    constexpr size_t FRAME_SAMPLES = 256;  // 512 bytes / 2 bytes per sample
    std::vector<int16_t> frame_samples(FRAME_SAMPLES);

    while (running_.load()) {
        // Read a frame's worth of samples from output buffer
        size_t read = output_buffer_.read(frame_samples.data(), FRAME_SAMPLES, true);

        if (read == 0) {
            if (output_buffer_.is_eof()) {
                break;
            }
            continue;
        }

        // If we got less than a full frame, pad with silence
        if (read < FRAME_SAMPLES) {
            std::fill(frame_samples.begin() + read, frame_samples.end(), 0);
        }

        // Convert to bytes and send
        std::vector<uint8_t> frame_bytes(FRAME_SAMPLES * sizeof(int16_t));
        int16_t* dst = reinterpret_cast<int16_t*>(frame_bytes.data());
        std::copy(frame_samples.begin(), frame_samples.end(), dst);

        send_frame(frame_bytes);
    }
}

void AudioManager::process_vad(const int16_t* data, size_t samples) {
    if (!data || samples == 0) return;

    // Simple energy-based VAD
    // Calculate RMS energy
    double sum_sq = 0.0;
    for (size_t i = 0; i < samples; ++i) {
        double sample = data[i] / 32768.0;  // Normalize to [-1, 1]
        sum_sq += sample * sample;
    }
    double rms = std::sqrt(sum_sq / samples);

    // Compare with threshold
    bool speech = rms > vad_threshold_.load();
    speech_detected_ = speech;
}

void AudioManager::send_frame(const std::vector<uint8_t>& frame) {
    if (frame_output_callback_) {
        frame_output_callback_(frame);
    }
}

} // namespace void_link::audio
#pragma once

#include "pcm_buffer.hpp"
#include "resampler.hpp"
#include <memory>
#include <functional>
#include <atomic>
#include <thread>

namespace void_link::audio {

class AudioManager {
public:
    using PcmCallback = std::function<void(const int16_t*, size_t)>;  // PCM data, samples
    using FrameCallback = std::function<void(const std::vector<uint8_t>&)>;  // 512-byte frames

    struct Config {
        int sample_rate = 16000;
        int channels = 1;
        int frame_size_bytes = 512;
        int buffer_duration_seconds = 60;
        bool vad_enabled = true;
        float vad_threshold = 0.5f;
    };

    explicit AudioManager(const Config& config);
    ~AudioManager();

    // Start/stop audio processing
    bool start();
    void stop();

    // Input: called by UART when MIC_PCM frames arrive
    void on_mic_frame(const std::vector<uint8_t>& frame);

    // Output: called when we need to send SPK_PCM frames
    void set_frame_output_callback(FrameCallback cb) { frame_output_callback_ = std::move(cb); }

    // TTS output: called by TTS engine with synthesized audio
    void on_tts_audio(const int16_t* data, size_t samples);

    // Get VAD state
    bool is_speech_detected() const { return speech_detected_.load(); }

    // Get buffer for direct access (STT reading)
    PcmBuffer& get_input_buffer() { return input_buffer_; }

    // Configuration
    void set_vad_enabled(bool enabled) { vad_enabled_ = enabled; }
    void set_vad_threshold(float threshold) { vad_threshold_ = threshold; }

private:
    Config config_;
    std::atomic<bool> running_{false};

    // Buffers
    PcmBuffer input_buffer_;
    PcmBuffer output_buffer_;

    // Resampler (if needed)
    std::unique_ptr<Resampler> resampler_;

    // VAD
    std::atomic<bool> vad_enabled_{true};
    std::atomic<float> vad_threshold_{0.5f};
    std::atomic<bool> speech_detected_{false};

    // Callbacks
    FrameCallback frame_output_callback_;

    // Processing threads
    std::thread output_thread_;

    // Output processing thread
    void output_processing_thread();

    // VAD processing (simple energy-based for now)
    void process_vad(const int16_t* data, size_t samples);

    // Send frame to output callback
    void send_frame(const std::vector<uint8_t>& frame);
};

} // namespace void_link::audio
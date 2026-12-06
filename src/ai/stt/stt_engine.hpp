#pragma once

#include <string>
#include <vector>
#include <functional>
#include <memory>
#include <atomic>

namespace void_link::ai::stt {

struct SttResult {
    std::string text;
    bool is_final = false;
    float confidence = 0.0f;
    int64_t timestamp_ms = 0;
};

class SttEngine {
public:
    using ResultCallback = std::function<void(const SttResult&)>;

    virtual ~SttEngine() = default;

    // Initialize the engine with model path
    virtual bool initialize(const std::string& model_path, int num_threads = 4) = 0;

    // Start streaming recognition
    virtual bool start(ResultCallback callback) = 0;

    // Stop recognition
    virtual void stop() = 0;

    // Feed audio data (16kHz, 16-bit mono PCM)
    virtual bool feed_audio(const int16_t* data, size_t samples) = 0;

    // Check if engine is ready
    virtual bool is_ready() const = 0;

    // Get engine name
    virtual std::string get_name() const = 0;

    // Get sample rate requirement
    virtual int get_sample_rate() const = 0;
};

// Factory function
std::unique_ptr<SttEngine> create_stt_engine(const std::string& engine_name);

} // namespace void_link::ai::stt
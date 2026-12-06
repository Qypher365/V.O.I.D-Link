#pragma once

#include <string>
#include <vector>
#include <functional>
#include <memory>

namespace void_link::ai::tts {

struct TtsResult {
    std::vector<int16_t> audio_data;
    int sample_rate = 16000;
    bool success = false;
    std::string error_message;
};

class TtsEngine {
public:
    using ResultCallback = std::function<void(const TtsResult&)>;

    virtual ~TtsEngine() = default;

    // Initialize the engine with model/voice path
    virtual bool initialize(const std::string& model_path, const std::string& voice = "") = 0;

    // Synthesize text to speech (blocking)
    virtual TtsResult synthesize(const std::string& text) = 0;

    // Synthesize text to speech (async with callback)
    virtual bool synthesize_async(const std::string& text, ResultCallback callback) = 0;

    // Check if engine is ready
    virtual bool is_ready() const = 0;

    // Get engine name
    virtual std::string get_name() const = 0;

    // Get sample rate
    virtual int get_sample_rate() const = 0;

    // Set speech rate (1.0 = normal)
    virtual void set_rate(float rate) = 0;

    // Set volume (1.0 = normal)
    virtual void set_volume(float volume) = 0;
};

// Factory function
std::unique_ptr<TtsEngine> create_tts_engine(const std::string& engine_name);

} // namespace void_link::ai::tts
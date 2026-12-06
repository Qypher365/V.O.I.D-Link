#pragma once

#include <memory>

namespace void_link::ai::vad {

class VadEngine {
public:
    virtual ~VadEngine() = default;

    // Initialize the VAD engine
    virtual bool initialize(const std::string& model_path = "", float threshold = 0.5f) = 0;

    // Process audio frame and return speech probability (0.0 to 1.0)
    virtual float process(const int16_t* data, size_t samples) = 0;

    // Check if speech is detected (based on threshold)
    virtual bool is_speech(float probability) const = 0;

    // Reset internal state
    virtual void reset() = 0;

    // Get engine name
    virtual std::string get_name() const = 0;

    // Get sample rate requirement
    virtual int get_sample_rate() const = 0;
};

// Factory function
std::unique_ptr<VadEngine> create_vad_engine(const std::string& engine_name);

} // namespace void_link::ai::vad
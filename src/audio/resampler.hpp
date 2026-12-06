#pragma once

#include <vector>
#include <memory>
#include <cstdint>

namespace void_link::audio {

class Resampler {
public:
    virtual ~Resampler() = default;

    // Resample from input sample rate to output sample rate
    // Returns number of output samples written
    virtual size_t process(const int16_t* input, size_t input_samples,
                          int16_t* output, size_t max_output_samples) = 0;

    // Get the delay in samples introduced by the resampler
    virtual size_t get_delay_samples() const = 0;

    // Reset internal state
    virtual void reset() = 0;
};

// Linear interpolation resampler (simple, fast, good enough for 16kHz <-> 48kHz etc)
class LinearResampler : public Resampler {
public:
    LinearResampler(int input_rate, int output_rate);
    ~LinearResampler() override = default;

    size_t process(const int16_t* input, size_t input_samples,
                  int16_t* output, size_t max_output_samples) override;

    size_t get_delay_samples() const override { return 0; }
    void reset() override { last_input_ = 0; has_last_ = false; }

private:
    int input_rate_;
    int output_rate_;
    double ratio_;
    int16_t last_input_ = 0;
    bool has_last_ = false;
};

// Factory function
std::unique_ptr<Resampler> create_resampler(int input_rate, int output_rate);

} // namespace void_link::audio
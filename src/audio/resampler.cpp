#include "resampler.hpp"
#include <algorithm>
#include <cmath>

namespace void_link::audio {

LinearResampler::LinearResampler(int input_rate, int output_rate)
    : input_rate_(input_rate)
    , output_rate_(output_rate)
    , ratio_(static_cast<double>(input_rate) / static_cast<double>(output_rate)) {}

size_t LinearResampler::process(const int16_t* input, size_t input_samples,
                               int16_t* output, size_t max_output_samples) {
    if (!input || !output || input_samples == 0 || max_output_samples == 0) {
        return 0;
    }

    size_t output_samples = 0;
    double input_index = 0.0;

    // If we have a previous sample, use it for interpolation at the start
    if (has_last_) {
        // We'll handle this by starting from a virtual sample before index 0
    }

    while (output_samples < max_output_samples && input_index < static_cast<double>(input_samples - 1)) {
        size_t idx = static_cast<size_t>(input_index);
        double frac = input_index - idx;

        int16_t sample1 = input[idx];
        int16_t sample2 = input[idx + 1];

        // Linear interpolation
        double interpolated = sample1 + frac * (sample2 - sample1);
        output[output_samples] = static_cast<int16_t>(std::round(interpolated));

        output_samples++;
        input_index += ratio_;
    }

    // Save the last input sample for next call
    if (input_samples > 0) {
        last_input_ = input[input_samples - 1];
        has_last_ = true;
    }

    return output_samples;
}

std::unique_ptr<Resampler> create_resampler(int input_rate, int output_rate) {
    if (input_rate == output_rate) {
        return nullptr; // No resampling needed
    }
    return std::make_unique<LinearResampler>(input_rate, output_rate);
}

} // namespace void_link::audio
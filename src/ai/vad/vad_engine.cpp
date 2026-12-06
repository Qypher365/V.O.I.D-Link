#include "vad_engine.hpp"
#include <cmath>
#include <algorithm>

namespace void_link::ai::vad {

class EnergyVadEngine : public VadEngine {
public:
    EnergyVadEngine() = default;
    ~EnergyVadEngine() override = default;

    bool initialize(const std::string& model_path = "", float threshold = 0.5f) override {
        threshold_ = threshold;
        sample_rate_ = 16000;
        initialized_ = true;
        return true;
    }

    float process(const int16_t* data, size_t samples) override {
        if (!data || samples == 0) {
            return 0.0f;
        }

        double sum_sq = 0.0;
        for (size_t i = 0; i < samples; ++i) {
            double sample = data[i] / 32768.0;
            sum_sq += sample * sample;
        }
        double rms = std::sqrt(sum_sq / samples);

        float probability = static_cast<float>(std::min(1.0, rms * 10.0));
        return probability;
    }

    bool is_speech(float probability) const override {
        return probability >= threshold_;
    }

    void reset() override {}

    std::string get_name() const override {
        return "energy";
    }

    int get_sample_rate() const override {
        return sample_rate_;
    }

private:
    float threshold_ = 0.5f;
    int sample_rate_ = 16000;
    bool initialized_ = false;
};

std::unique_ptr<VadEngine> create_vad_engine(const std::string& engine_name) {
    if (engine_name == "energy" || engine_name == "silero") {
        return std::make_unique<EnergyVadEngine>();
    }
    return nullptr;
}

} // namespace void_link::ai::vad
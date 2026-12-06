#include "vad_engine.hpp"
#include <cmath>

namespace void_link::ai::vad {

class EnergyVadEngine : public VadEngine {
public:
    EnergyVadEngine() = default;
    ~EnergyVadEngine() override = default;
    bool initialize(const std::string& model_path = "", float threshold = 0.5f) override { return true; }
    float process(const int16_t* data, size_t samples) override { return 0.0f; }
    bool is_speech(float probability) const override { return false; }
    void reset() override {}
    std::string get_name() const override { return "energy"; }
    int get_sample_rate() const override { return 16000; }
};

} // namespace void_link::ai::vad

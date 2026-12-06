#include "stt_engine.hpp"

namespace void_link::ai::stt {

std::unique_ptr<SttEngine> create_stt_engine(const std::string& engine_name) {
    if (engine_name == "vosk") {
        // This will be implemented in vosk_stt.cpp
        return nullptr;
    }
    // Add sherpa-onnx when available
    return nullptr;
}

} // namespace void_link::ai::stt
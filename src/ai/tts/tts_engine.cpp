#include "tts_engine.hpp"

namespace void_link::ai::tts {

std::unique_ptr<TtsEngine> create_tts_engine(const std::string& engine_name) {
    if (engine_name == "pyttsx3") {
        // This will be implemented in pyttsx3_tts.cpp
        return nullptr;
    }
    // Add sherpa-onnx when available
    return nullptr;
}

} // namespace void_link::ai::tts
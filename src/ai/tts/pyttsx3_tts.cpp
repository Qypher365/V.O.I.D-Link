#include "tts_engine.hpp"
#include <pybind11/embed.h>
#include <pybind11/stl.h>
#include <memory>
#include <iostream>
#include <mutex>

namespace py = pybind11;
namespace void_link::ai::tts {

class Pyttsx3TtsEngine : public TtsEngine {
public:
    Pyttsx3TtsEngine() = default;
    ~Pyttsx3TtsEngine() override = default;

    bool initialize(const std::string& model_path, const std::string& voice = "") override {
        if (initialized_) {
            return true;
        }

        try {
            // Initialize Python interpreter if not already done
            if (!py::detail::get_internals().registered_modules_py.contains("__main__")) {
                py::initialize_interpreter();
            }

            py::module_ pyttsx3 = py::module_::import("pyttsx3");
            engine_ = pyttsx3.attr("init")();

            // Set properties
            if (!voice.empty()) {
                try {
                    engine_.attr("setProperty")("voice", voice);
                } catch (...) {
                    // Voice might not be available, ignore
                }
            }

            engine_.attr("setProperty")("rate", 150);
            engine_.attr("setProperty")("volume", 1.0);

            initialized_ = true;
            return true;
        } catch (const py::error_already_set& e) {
            std::cerr << "Python error initializing pyttsx3: " << e.what() << std::endl;
            return false;
        } catch (const std::exception& e) {
            std::cerr << "Error initializing pyttsx3: " << e.what() << std::endl;
            return false;
        }
    }

    TtsResult synthesize(const std::string& text) override {
        TtsResult result;
        result.success = false;

        if (!initialized_) {
            result.error_message = "Engine not initialized";
            return result;
        }

        try {
            // pyttsx3 doesn't directly return audio data, we need to use a workaround
            // Save to a temporary WAV file and read it back
            std::string temp_file = "/tmp/void_link_tts_" + std::to_string(std::hash<std::string>{}(text)) + ".wav";

            engine_.attr("save_to_file")(text, temp_file);
            engine_.attr("runAndWait")();

            // Read the WAV file
            // For simplicity, we'll use Python's wave module
            py::module_ wave = py::module_::import("wave");
            py::object wav_file = wave.attr("open")(temp_file, "rb");

            int n_channels = wav_file.attr("getnchannels")().cast<int>();
            int sample_width = wav_file.attr("getsampwidth")().cast<int>();
            int frame_rate = wav_file.attr("getframerate")().cast<int>();
            int n_frames = wav_file.attr("getnframes")().cast<int>();

            py::bytes audio_bytes = wav_file.attr("readframes")(n_frames);
            wav_file.attr("close")();

            // Convert to int16_t
            std::string audio_str = audio_bytes.cast<std::string>();
            if (sample_width == 2) {  // 16-bit
                const int16_t* samples = reinterpret_cast<const int16_t*>(audio_str.data());
                size_t num_samples = audio_str.size() / 2;

                // If stereo, convert to mono
                if (n_channels == 2) {
                    result.audio_data.resize(num_samples / 2);
                    for (size_t i = 0; i < num_samples / 2; ++i) {
                        // Average left and right channels
                        int32_t sum = samples[i * 2] + samples[i * 2 + 1];
                        result.audio_data[i] = static_cast<int16_t>(sum / 2);
                    }
                } else {
                    result.audio_data.assign(samples, samples + num_samples);
                }

                result.sample_rate = frame_rate;
                result.success = true;
            } else {
                result.error_message = "Unsupported sample width: " + std::to_string(sample_width);
            }

            // Clean up temp file
            std::remove(temp_file.c_str());

        } catch (const py::error_already_set& e) {
            result.error_message = "Python error: " + std::string(e.what());
        } catch (const std::exception& e) {
            result.error_message = "Error: " + std::string(e.what());
        }

        return result;
    }

    bool synthesize_async(const std::string& text, ResultCallback callback) override {
        // For pyttsx3, just do it synchronously in a thread
        std::thread([this, text, callback]() {
            auto result = synthesize(text);
            if (callback) {
                callback(result);
            }
        }).detach();
        return true;
    }

    bool is_ready() const override {
        return initialized_;
    }

    std::string get_name() const override {
        return "pyttsx3";
    }

    int get_sample_rate() const override {
        return 16000;  // We'll resample if needed
    }

    void set_rate(float rate) override {
        if (initialized_) {
            try {
                engine_.attr("setProperty")("rate", static_cast<int>(rate * 150));
            } catch (...) {}
        }
    }

    void set_volume(float volume) override {
        if (initialized_) {
            try {
                engine_.attr("setProperty")("volume", volume);
            } catch (...) {}
        }
    }

private:
    py::object engine_;
    std::atomic<bool> initialized_{false};
    std::mutex mutex_;
};

std::unique_ptr<TtsEngine> create_tts_engine(const std::string& engine_name) {
    if (engine_name == "pyttsx3") {
        return std::make_unique<Pyttsx3TtsEngine>();
    }
    // Add sherpa-onnx when available
    return nullptr;
}

} // namespace void_link::ai::tts
#include "stt_engine.hpp"
#include <vosk/vosk.h>
#include <memory>
#include <iostream>
#include <atomic>
#include <thread>

namespace void_link::ai::stt {

class VoskSttEngine : public SttEngine {
public:
    VoskSttEngine() = default;
    ~VoskSttEngine() override {
        stop();
    }

    bool initialize(const std::string& model_path, int num_threads = 4) override {
        if (model_) {
            return true; // Already initialized
        }

        model_ = std::unique_ptr<VoskModel, decltype(&vosk_model_free)>(
            vosk_model_new(model_path.c_str()), vosk_model_free
        );

        if (!model_) {
            std::cerr << "Failed to load Vosk model from: " << model_path << std::endl;
            return false;
        }

        recognizer_ = std::unique_ptr<VoskRecognizer, decltype(&vosk_recognizer_free)>(
            vosk_recognizer_new(model_.get(), 16000.0f), vosk_recognizer_free
        );

        if (!recognizer_) {
            std::cerr << "Failed to create Vosk recognizer" << std::endl;
            return false;
        }

        // Set max alternatives and other options
        vosk_recognizer_set_max_alternatives(recognizer_.get(), 1);
        vosk_recognizer_set_words(recognizer_.get(), true);

        num_threads_ = num_threads;
        initialized_ = true;
        return true;
    }

    bool start(ResultCallback callback) override {
        if (!initialized_) {
            return false;
        }

        callback_ = std::move(callback);
        running_ = true;
        return true;
    }

    void stop() override {
        running_ = false;
        callback_ = nullptr;
    }

    bool feed_audio(const int16_t* data, size_t samples) override {
        if (!running_ || !recognizer_ || !data || samples == 0) {
            return false;
        }

        // Vosk expects bytes
        const char* audio_data = reinterpret_cast<const char*>(data);
        size_t audio_bytes = samples * sizeof(int16_t);

        if (vosk_recognizer_accept_waveform(recognizer_.get(), audio_data, audio_bytes)) {
            // Final result
            const char* result = vosk_recognizer_result(recognizer_.get());
            if (result && callback_) {
                SttResult stt_result;
                stt_result.text = parse_json_text(result);
                stt_result.is_final = true;
                stt_result.confidence = parse_json_confidence(result);
                callback_(stt_result);
            }
        } else {
            // Partial result
            const char* partial = vosk_recognizer_partial_result(recognizer_.get());
            if (partial && callback_) {
                SttResult stt_result;
                stt_result.text = parse_json_partial(partial);
                stt_result.is_final = false;
                callback_(stt_result);
            }
        }

        return true;
    }

    bool is_ready() const override {
        return initialized_ && model_ && recognizer_;
    }

    std::string get_name() const override {
        return "vosk";
    }

    int get_sample_rate() const override {
        return 16000;
    }

private:
    std::unique_ptr<VoskModel, decltype(&vosk_model_free)> model_{nullptr, vosk_model_free};
    std::unique_ptr<VoskRecognizer, decltype(&vosk_recognizer_free)> recognizer_{nullptr, vosk_recognizer_free};

    ResultCallback callback_;
    std::atomic<bool> running_{false};
    std::atomic<bool> initialized_{false};
    int num_threads_ = 4;

    std::string parse_json_text(const char* json) {
        // Simple JSON parsing for "text" field
        const char* text_start = strstr(json, "\"text\"");
        if (!text_start) return "";
        text_start = strchr(text_start, ':');
        if (!text_start) return "";
        text_start = strchr(text_start, '"');
        if (!text_start) return "";
        text_start++;
        const char* text_end = strchr(text_start, '"');
        if (!text_end) return "";
        return std::string(text_start, text_end - text_start);
    }

    std::string parse_json_partial(const char* json) {
        const char* partial_start = strstr(json, "\"partial\"");
        if (!partial_start) return "";
        partial_start = strchr(partial_start, ':');
        if (!partial_start) return "";
        partial_start = strchr(partial_start, '"');
        if (!partial_start) return "";
        partial_start++;
        const char* partial_end = strchr(partial_start, '"');
        if (!partial_end) return "";
        return std::string(partial_start, partial_end - partial_start);
    }

    float parse_json_confidence(const char* json) {
        // Try to find confidence in alternatives
        const char* conf_start = strstr(json, "\"conf\"");
        if (!conf_start) return 0.0f;
        conf_start = strchr(conf_start, ':');
        if (!conf_start) return 0.0f;
        conf_start++;
        while (*conf_start == ' ' || *conf_start == '\t') conf_start++;
        return static_cast<float>(atof(conf_start));
    }
};

std::unique_ptr<SttEngine> create_stt_engine(const std::string& engine_name) {
    if (engine_name == "vosk") {
        return std::make_unique<VoskSttEngine>();
    }
    // Add sherpa-onnx when available
    return nullptr;
}

} // namespace void_link::ai::stt
#include "llm_engine.hpp"
#include <chrono>
#include <thread>
#include <random>

namespace void_link::ai::llm {

class DummyLlmEngine : public LlmEngine {
public:
    DummyLlmEngine() = default;
    ~DummyLlmEngine() override = default;

    bool initialize(const std::string& model_path, int context_size = 4096,
                   int num_threads = 4, bool use_npu = false) override {
        model_path_ = model_path;
        context_size_ = context_size;
        num_threads_ = num_threads;
        use_npu_ = use_npu;
        initialized_ = true;
        return true;
    }

    LlmResult generate(const std::vector<LlmMessage>& messages,
                      float temperature = 0.7f, float top_p = 0.9f,
                      int max_tokens = 512) override {
        LlmResult result;
        result.success = false;

        if (!initialized_) {
            result.error_message = "Engine not initialized";
            return result;
        }

        std::this_thread::sleep_for(std::chrono::milliseconds(100));

        std::string last_user_message;
        for (auto it = messages.rbegin(); it != messages.rend(); ++it) {
            if (it->role == LlmMessage::Role::USER) {
                last_user_message = it->content;
                break;
            }
        }

        if (last_user_message.empty()) {
            result.text = "I didn't receive any message.";
        } else if (last_user_message.find("hello") != std::string::npos ||
                   last_user_message.find("hi") != std::string::npos) {
            result.text = "Hello! How can I help you today?";
        } else if (last_user_message.find("emergency") != std::string::npos ||
                   last_user_message.find("help") != std::string::npos) {
            result.text = "EMERGENCY: I understand this is an emergency. Please describe the situation so I can provide guidance.";
        } else if (last_user_message.find("send") != std::string::npos ||
                   last_user_message.find("tell") != std::string::npos ||
                   last_user_message.find("message") != std::string::npos) {
            result.text = "I can help you send a message. What would you like me to say?";
        } else {
            result.text = "I understand. This is a simulated response from the dummy LLM engine.";
        }

        result.success = true;
        result.tokens_generated = static_cast<int>(result.text.length() / 4);
        result.latency_ms = 100.0f;

        return result;
    }

    bool generate_async(const std::vector<LlmMessage>& messages,
                       float temperature, float top_p, int max_tokens,
                       ResultCallback callback) override {
        std::thread([this, messages, temperature, top_p, max_tokens, callback]() {
            auto result = generate(messages, temperature, top_p, max_tokens);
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
        return "dummy";
    }

    void reset_context() override {}

private:
    std::string model_path_;
    int context_size_ = 4096;
    int num_threads_ = 4;
    bool use_npu_ = false;
    std::atomic<bool> initialized_{false};
};

std::unique_ptr<LlmEngine> create_llm_engine(const std::string& engine_name) {
    if (engine_name == "dummy" || engine_name == "rkllm" || engine_name == "llama.cpp") {
        return std::make_unique<DummyLlmEngine>();
    }
    return nullptr;
}

} // namespace void_link::ai::llm
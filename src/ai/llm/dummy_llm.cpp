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
        if (!initialized_) return result;
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
        result.text = "Simulated LLM response.";
        result.success = true;
        return result;
    }

    bool generate_async(const std::vector<LlmMessage>& messages,
                       float temperature, float top_p, int max_tokens,
                       ResultCallback callback) override {
        auto res = generate(messages, temperature, top_p, max_tokens);
        if (callback) callback(res);
        return true;
    }

    bool is_ready() const override { return initialized_; }
    std::string get_name() const override { return "dummy"; }
    void reset_context() override {}

private:
    std::string model_path_;
    int context_size_ = 4096;
    int num_threads_ = 4;
    bool use_npu_ = false;
    bool initialized_ = false;
};

} // namespace void_link::ai::llm

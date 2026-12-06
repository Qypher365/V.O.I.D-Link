#pragma once

#include <string>
#include <vector>
#include <functional>
#include <memory>

namespace void_link::ai::llm {

struct LlmResult {
    std::string text;
    bool success = false;
    std::string error_message;
    int tokens_generated = 0;
    float latency_ms = 0.0f;
};

struct LlmMessage {
    enum class Role { SYSTEM, USER, ASSISTANT };
    Role role;
    std::string content;
};

class LlmEngine {
public:
    using ResultCallback = std::function<void(const LlmResult&)>;

    virtual ~LlmEngine() = default;

    // Initialize the engine with model path
    virtual bool initialize(const std::string& model_path, int context_size = 4096,
                           int num_threads = 4, bool use_npu = false) = 0;

    // Generate response (blocking)
    virtual LlmResult generate(const std::vector<LlmMessage>& messages,
                              float temperature = 0.7f, float top_p = 0.9f,
                              int max_tokens = 512) = 0;

    // Generate response (async)
    virtual bool generate_async(const std::vector<LlmMessage>& messages,
                               float temperature, float top_p, int max_tokens,
                               ResultCallback callback) = 0;

    // Check if engine is ready
    virtual bool is_ready() const = 0;

    // Get engine name
    virtual std::string get_name() const = 0;

    // Reset conversation context
    virtual void reset_context() = 0;
};

// Factory function
std::unique_ptr<LlmEngine> create_llm_engine(const std::string& engine_name);

} // namespace void_link::ai::llm
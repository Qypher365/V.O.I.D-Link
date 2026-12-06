#pragma once

#include <string>
#include <optional>
#include <nlohmann/json.hpp>

namespace void_link {

struct UartConfig {
    std::string device = "/dev/ttyS4";
    int baud_rate = 921600;
    int data_bits = 8;
    std::string parity = "none";
    int stop_bits = 1;
    std::string flow_control = "none";
    int read_timeout_ms = 100;
    int write_timeout_ms = 100;
    int max_payload_size = 2048;
};

struct AudioConfig {
    int sample_rate = 16000;
    int channels = 1;
    int bit_depth = 16;
    int frame_size_bytes = 512;
    int frame_duration_ms = 16;
    int buffer_duration_seconds = 60;
    bool vad_enabled = true;
    float vad_threshold = 0.5f;
};

struct SttConfig {
    std::string engine = "sherpa-onnx";
    std::string model_path = "";
    std::string fallback_engine = "vosk";
    std::string fallback_model_path = "";
    int num_threads = 4;
    int sample_rate = 16000;
    int feature_dim = 80;
    bool enable_streaming = true;
};

struct TtsConfig {
    std::string engine = "sherpa-onnx";
    std::string model_path = "";
    std::string fallback_engine = "pyttsx3";
    int sample_rate = 16000;
    std::string voice = "en_US-lessac-medium";
    float length_scale = 1.0f;
    float noise_scale = 0.667f;
    float noise_scale_w = 0.8f;
};

struct LlmConfig {
    std::string engine = "rkllm";
    std::string model_path = "";
    std::string fallback_engine = "llama.cpp";
    std::string fallback_model_path = "";
    int context_size = 4096;
    int max_tokens = 512;
    float temperature = 0.7f;
    float top_p = 0.9f;
    int num_threads = 4;
    bool use_npu = true;
};

struct VadConfig {
    std::string engine = "silero";
    std::string model_path = "";
    float threshold = 0.5f;
    int min_speech_duration_ms = 250;
    int min_silence_duration_ms = 100;
    int sample_rate = 16000;
};

struct EmergencyConfig {
    std::string knowledge_base_path = "";
    bool enabled = true;
    std::vector<std::string> categories;
    int max_response_length = 200;
    bool safety_rules_strict = true;
};

struct CommunicationConfig {
    int lora_tx_timeout_ms = 5000;
    int lora_ack_timeout_ms = 10000;
    int max_retransmissions = 3;
    bool message_confirmation_required = true;
    bool emergency_alert_priority = true;
};

struct PowerConfig {
    int inactivity_timeout_seconds = 300;
    int shutdown_grace_period_seconds = 3;
    int boot_timeout_seconds = 60;
    int heartbeat_interval_seconds = 2;
    int heartbeat_timeout_seconds = 1;
    int max_missed_heartbeats = 3;
};

struct SimulatorConfig {
    bool enabled = false;
    std::string virtual_port = "/tmp/void_link_sim";
    int latency_ms = 10;
    float corruption_rate = 0.0f;
};

struct AppConfig {
    std::string name = "void_link_ai";
    std::string version = "0.1.0";
    std::string log_level = "info";
    std::string data_directory = "/var/lib/void_link";
    std::string config_directory = "/etc/void_link";

    UartConfig uart;
    AudioConfig audio;
    SttConfig stt;
    TtsConfig tts;
    LlmConfig llm;
    VadConfig vad;
    EmergencyConfig emergency;
    CommunicationConfig communication;
    PowerConfig power;
    SimulatorConfig simulator;
};

class Configuration {
public:
    explicit Configuration(const std::string& config_path = "");
    ~Configuration() = default;

    bool load(const std::string& config_path);
    bool save(const std::string& config_path) const;

    const AppConfig& get() const { return config_; }
    AppConfig& get_mutable() { return config_; }

    static AppConfig create_default();

private:
    AppConfig config_;
    std::string config_path_;

    void parse_uart(const nlohmann::json& j);
    void parse_audio(const nlohmann::json& j);
    void parse_stt(const nlohmann::json& j);
    void parse_tts(const nlohmann::json& j);
    void parse_llm(const nlohmann::json& j);
    void parse_vad(const nlohmann::json& j);
    void parse_emergency(const nlohmann::json& j);
    void parse_communication(const nlohmann::json& j);
    void parse_power(const nlohmann::json& j);
    void parse_simulator(const nlohmann::json& j);
    void parse_app(const nlohmann::json& j);
};

} // namespace void_link
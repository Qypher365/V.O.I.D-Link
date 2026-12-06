#pragma once

#include "../core/configuration.hpp"
#include "../uart/uart_manager.hpp"
#include "../uart/heartbeat.hpp"
#include "../audio/audio_manager.hpp"
#include "../ai/stt/stt_engine.hpp"
#include "../ai/tts/tts_engine.hpp"
#include "../ai/llm/llm_engine.hpp"
#include "../ai/vad/vad_engine.hpp"
#include "../emergency/emergency_manager.hpp"
#include "../communication/message_manager.hpp"
#include "../power/power_manager.hpp"
#include <atomic>
#include <thread>
#include <memory>
#include <functional>

namespace void_link {

class Application {
public:
    using LogCallback = std::function<void(const std::string&, const std::string&)>;  // level, message

    explicit Application(const std::string& config_path = "");
    ~Application();

    // Initialize all subsystems
    bool initialize();

    // Start the application
    bool start();

    // Stop the application
    void stop();

    // Main run loop (blocking)
    int run();

    // Handle incoming UART frames
    void on_uart_frame(const uart::Frame& frame);

    // Handle UART status changes
    void on_uart_status(bool connected, const std::string& message);

    // Set log callback
    void set_log_callback(LogCallback cb) { log_callback_ = std::move(cb); }

    // Get configuration
    const Configuration& get_config() const { return config_; }
    Configuration& get_mutable_config() { return config_; }

    // Get subsystem status
    bool is_stt_ready() const;
    bool is_tts_ready() const;
    bool is_llm_ready() const;
    bool is_emergency_ready() const;

    // Get current operating mode
    uart::OperatingMode get_mode() const { return current_mode_.load(); }

private:
    // Subsystem initialization
    bool init_uart();
    bool init_audio();
    bool init_stt();
    bool init_tts();
    bool init_llm();
    bool init_vad();
    bool init_emergency();
    bool init_communication();
    bool init_power();

    // Processing loops
    void stt_processing_loop();
    void tts_processing_loop();
    void main_processing_loop();

    // Frame handlers
    void handle_mic_pcm(const uart::Frame& frame);
    void handle_spk_pcm(const uart::Frame& frame);
    void handle_ptt(const uart::Frame& frame);
    void handle_mode(const uart::Frame& frame);
    void handle_status(const uart::Frame& frame);
    void handle_lora_rx(const uart::Frame& frame);
    void handle_lora_tx_req(const uart::Frame& frame);
    void handle_lora_tx_result(const uart::Frame& frame);

    // STT result handler
    void on_stt_result(const ai::stt::SttResult& result);

    // TTS result handler
    void on_tts_result(const ai::tts::TtsResult& result);

    // LLM result handler
    void on_llm_result(const ai::llm::LlmResult& result);

    // Emergency response handler
    void on_emergency_response(const emergency::EmergencyResponse& response);

    // Send message via LoRa
    bool send_lora_message(const std::string& text, bool is_emergency);

    // Send status frame
    void send_status(uart::StatusCode status, const std::vector<uint8_t>& extra_payload = {});

    // Send speaker PCM frame
    void send_speaker_frame(const std::vector<uint8_t>& frame);

    // Log helper
    void log(const std::string& level, const std::string& message);

    Configuration config_;

    // Subsystems
    std::unique_ptr<uart::UartManager> uart_manager_;
    std::unique_ptr<uart::HeartbeatManager> heartbeat_manager_;
    std::unique_ptr<audio::AudioManager> audio_manager_;
    std::unique_ptr<ai::stt::SttEngine> stt_engine_;
    std::unique_ptr<ai::tts::TtsEngine> tts_engine_;
    std::unique_ptr<ai::llm::LlmEngine> llm_engine_;
    std::unique_ptr<ai::vad::VadEngine> vad_engine_;
    std::unique_ptr<emergency::EmergencyManager> emergency_manager_;
    std::unique_ptr<communication::MessageManager> message_manager_;
    std::unique_ptr<power::PowerManager> power_manager_;

    // State
    std::atomic<bool> running_{false};
    std::atomic<bool> initialized_{false};
    std::atomic<uart::OperatingMode> current_mode_{uart::OperatingMode::WALKIE_TALKIE};
    std::atomic<bool> ptt_pressed_{false};
    std::atomic<uint8_t> sequence_counter_{0};

    // Threads
    std::thread stt_thread_;
    std::thread tts_thread_;
    std::thread main_thread_;

    // Callbacks
    LogCallback log_callback_;

    // For audio processing
    std::vector<int16_t> stt_audio_buffer_;
    std::chrono::steady_clock::time_point last_stt_time_;
};

} // namespace void_link
#include "application.hpp"
#include <chrono>
#include <thread>
#include <iostream>
#include <sstream>
#include <iomanip>

namespace void_link {

Application::Application(const std::string& config_path)
    : config_(config_path) {}

Application::~Application() {
    stop();
}

bool Application::initialize() {
    if (initialized_.load()) {
        return true;
    }

    log("info", "Initializing V.O.I.D Link AI application...");

    // Load configuration
    if (!config_.load("")) {
        log("warning", "Using default configuration");
    }

    // Initialize subsystems
    if (!init_uart()) return false;
    if (!init_audio()) return false;
    if (!init_stt()) return false;
    if (!init_tts()) return false;
    if (!init_llm()) return false;
    if (!init_vad()) return false;
    if (!init_emergency()) return false;
    if (!init_communication()) return false;
    if (!init_power()) return false;

    initialized_ = true;
    log("info", "All subsystems initialized successfully");
    return true;
}

bool Application::start() {
    if (!initialized_.load() && !initialize()) {
        return false;
    }

    if (running_.load()) {
        return true;
    }

    running_ = true;
    log("info", "Starting V.O.I.D Link AI application...");

    // Start UART
    if (!uart_manager_->start()) {
        log("error", "Failed to start UART manager");
        return false;
    }

    // Start heartbeat
    heartbeat_manager_->start(
        [this]() -> bool {
            send_status(uart::StatusCode::PING);
            return true;
        },
        [this]() {
            log("error", "Heartbeat timeout - RK3576 unresponsive");
            power_manager_->request_shutdown();
        },
        [this]() {
            log("info", "Heartbeat shutdown requested");
        }
    );

    // Start audio
    if (!audio_manager_->start()) {
        log("error", "Failed to start audio manager");
        return false;
    }

    // Start STT
    if (!stt_engine_->start([this](const ai::stt::SttResult& result) {
        on_stt_result(result);
    })) {
        log("error", "Failed to start STT engine");
        return false;
    }

    // Start power manager
    if (!power_manager_->start(
        [this]() {
            log("info", "Shutdown callback triggered");
            stop();
        },
        [this](const std::string& msg) {
            log("info", "Power: " + msg);
        }
    )) {
        log("error", "Failed to start power manager");
        return false;
    }

    // Notify power manager we're ready
    power_manager_->notify_ready();

    // Send READY status
    send_status(uart::StatusCode::READY);

    // Start main processing loop
    main_thread_ = std::thread(&Application::main_processing_loop, this);

    log("info", "Application started successfully");
    return true;
}

void Application::stop() {
    if (!running_.load()) {
        return;
    }

    log("info", "Stopping application...");

    running_ = false;

    // Stop subsystems
    if (stt_engine_) stt_engine_->stop();
    // if (tts_engine_) tts_engine_->set_rate(0.0f); // TtsEngine has no stop method
    if (audio_manager_) audio_manager_->stop();
    if (heartbeat_manager_) heartbeat_manager_->stop();
    if (uart_manager_) uart_manager_->stop();
    if (power_manager_) power_manager_->stop();

    // Join threads
    if (stt_thread_.joinable()) stt_thread_.join();
    if (tts_thread_.joinable()) tts_thread_.join();
    if (main_thread_.joinable()) main_thread_.join();

    // Send SHUTDOWN_DONE
    send_status(uart::StatusCode::SHUTDOWN_DONE);

    log("info", "Application stopped");
}

int Application::run() {
    if (!start()) {
        return 1;
    }

    // Wait for main thread or signal
    if (main_thread_.joinable()) {
        main_thread_.join();
    }

    return 0;
}

void Application::on_uart_frame(const uart::Frame& frame) {
    sequence_counter_ = frame.sequence;

    switch (frame.type) {
        case uart::MessageType::MIC_PCM:
            handle_mic_pcm(frame);
            break;
        case uart::MessageType::SPK_PCM:
            handle_spk_pcm(frame);
            break;
        case uart::MessageType::PTT:
            handle_ptt(frame);
            break;
        case uart::MessageType::MODE:
            handle_mode(frame);
            break;
        case uart::MessageType::STATUS:
            handle_status(frame);
            break;
        case uart::MessageType::LORA_RX:
            handle_lora_rx(frame);
            break;
        case uart::MessageType::LORA_TX_REQ:
            handle_lora_tx_req(frame);
            break;
        case uart::MessageType::LORA_TX_RESULT:
            handle_lora_tx_result(frame);
            break;
        default:
            log("warning", "Unknown frame type: " + uart::message_type_to_string(frame.type));
            break;
    }
}

void Application::on_uart_status(bool connected, const std::string& message) {
    log(connected ? "info" : "warning", "UART: " + message);
}

bool Application::init_uart() {
    const auto& uart_cfg = config_.get().uart;

    uart_manager_ = std::make_unique<uart::UartManager>(uart_cfg.device, uart_cfg.baud_rate);
    uart_manager_->set_frame_callback([this](const uart::Frame& frame) {
        on_uart_frame(frame);
    });
    uart_manager_->set_status_callback([this](bool connected, const std::string& msg) {
        on_uart_status(connected, msg);
    });

    const auto& power_cfg = config_.get().power;
    heartbeat_manager_ = std::make_unique<uart::HeartbeatManager>(
        power_cfg.heartbeat_interval_seconds,
        power_cfg.heartbeat_timeout_seconds,
        power_cfg.max_missed_heartbeats
    );

    return true;
}

bool Application::init_audio() {
    const auto& audio_cfg = config_.get().audio;

    audio::AudioManager::Config cfg;
    cfg.sample_rate = audio_cfg.sample_rate;
    cfg.channels = audio_cfg.channels;
    cfg.frame_size_bytes = audio_cfg.frame_size_bytes;
    cfg.buffer_duration_seconds = audio_cfg.buffer_duration_seconds;
    cfg.vad_enabled = audio_cfg.vad_enabled;
    cfg.vad_threshold = audio_cfg.vad_threshold;

    audio_manager_ = std::make_unique<audio::AudioManager>(cfg);
    audio_manager_->set_frame_output_callback([this](const std::vector<uint8_t>& frame) {
        send_speaker_frame(frame);
    });

    return true;
}

bool Application::init_stt() {
    const auto& stt_cfg = config_.get().stt;

    stt_engine_ = ai::stt::create_stt_engine(stt_cfg.engine);
    if (!stt_engine_) {
        log("warning", "STT engine '" + stt_cfg.engine + "' not available, trying fallback");
        stt_engine_ = ai::stt::create_stt_engine(stt_cfg.fallback_engine);
    }

    if (!stt_engine_) {
        log("error", "No STT engine available");
        return false;
    }

    std::string model_path = stt_cfg.model_path;
    if (model_path.empty() && stt_engine_->get_name() == "vosk") {
        model_path = stt_cfg.fallback_model_path;
    }

    if (!stt_engine_->initialize(model_path, stt_cfg.num_threads)) {
        log("error", "Failed to initialize STT engine");
        return false;
    }

    log("info", "STT engine initialized: " + stt_engine_->get_name());
    return true;
}

bool Application::init_tts() {
    const auto& tts_cfg = config_.get().tts;

    tts_engine_ = ai::tts::create_tts_engine(tts_cfg.engine);
    if (!tts_engine_) {
        log("warning", "TTS engine '" + tts_cfg.engine + "' not available, trying fallback");
        tts_engine_ = ai::tts::create_tts_engine(tts_cfg.fallback_engine);
    }

    if (!tts_engine_) {
        log("error", "No TTS engine available");
        return false;
    }

    std::string model_path = tts_cfg.model_path;
    if (model_path.empty() && tts_engine_->get_name() == "pyttsx3") {
        // pyttsx3 doesn't need a model path
        model_path = "";
    }

    if (!tts_engine_->initialize(model_path, tts_cfg.voice)) {
        log("error", "Failed to initialize TTS engine");
        return false;
    }

    tts_engine_->set_rate(tts_cfg.length_scale);
    tts_engine_->set_volume(1.0f);

    log("info", "TTS engine initialized: " + tts_engine_->get_name());
    return true;
}

bool Application::init_llm() {
    const auto& llm_cfg = config_.get().llm;

    llm_engine_ = ai::llm::create_llm_engine(llm_cfg.engine);
    if (!llm_engine_) {
        log("warning", "LLM engine '" + llm_cfg.engine + "' not available, trying fallback");
        llm_engine_ = ai::llm::create_llm_engine(llm_cfg.fallback_engine);
    }

    if (!llm_engine_) {
        log("error", "No LLM engine available");
        return false;
    }

    if (!llm_engine_->initialize(llm_cfg.model_path, llm_cfg.context_size,
                                llm_cfg.num_threads, llm_cfg.use_npu)) {
        log("error", "Failed to initialize LLM engine");
        return false;
    }

    log("info", "LLM engine initialized: " + llm_engine_->get_name());
    return true;
}

bool Application::init_vad() {
    const auto& vad_cfg = config_.get().vad;

    vad_engine_ = ai::vad::create_vad_engine(vad_cfg.engine);
    if (!vad_engine_) {
        log("warning", "VAD engine '" + vad_cfg.engine + "' not available, using energy");
        vad_engine_ = ai::vad::create_vad_engine("energy");
    }

    if (!vad_engine_) {
        log("error", "No VAD engine available");
        return false;
    }

    if (!vad_engine_->initialize(vad_cfg.model_path, vad_cfg.threshold)) {
        log("error", "Failed to initialize VAD engine");
        return false;
    }

    log("info", "VAD engine initialized: " + vad_engine_->get_name());
    return true;
}

bool Application::init_emergency() {
    const auto& emg_cfg = config_.get().emergency;

    emergency_manager_ = std::make_unique<emergency::EmergencyManager>();
    if (!emergency_manager_->initialize(emg_cfg.knowledge_base_path)) {
        log("warning", "Emergency knowledge base not found at: " + emg_cfg.knowledge_base_path);
        // Continue anyway - emergency manager will work with empty KB
    }

    emergency_manager_->set_enabled(emg_cfg.enabled);

    log("info", "Emergency manager initialized");
    return true;
}

bool Application::init_communication() {
    message_manager_ = std::make_unique<communication::MessageManager>();

    message_manager_->set_send_request_callback([this]([[maybe_unused]] const std::vector<uint8_t>& lora_data) {
        return send_lora_message("", false);  // Will be overridden with actual data
    });

    message_manager_->set_incoming_message_callback([this](const communication::IncomingMessage& msg) {
        log("info", "Received LoRa message: " + msg.text);
        // In AI mode, this could trigger TTS playback
        if (current_mode_ == uart::OperatingMode::AI_MODE) {
            auto result = tts_engine_->synthesize(msg.text);
            if (result.success) {
                audio_manager_->on_tts_audio(result.audio_data.data(), result.audio_data.size());
            }
        }
    });

    message_manager_->set_confirmation_request_callback([this](const std::string& message, [[maybe_unused]] bool is_emergency) {
        // Request user confirmation via TTS
        std::string confirm_text = "Send message: " + message + ". Press PTT to confirm.";
        auto result = tts_engine_->synthesize(confirm_text);
        if (result.success) {
            audio_manager_->on_tts_audio(result.audio_data.data(), result.audio_data.size());
        }
    });

    if (!message_manager_->initialize()) {
        log("error", "Failed to initialize message manager");
        return false;
    }

    log("info", "Communication manager initialized");
    return true;
}

bool Application::init_power() {
    const auto& power_cfg = config_.get().power;

    power::PowerManager::Config cfg;
    cfg.inactivity_timeout_seconds = power_cfg.inactivity_timeout_seconds;
    cfg.shutdown_grace_period_seconds = power_cfg.shutdown_grace_period_seconds;
    cfg.boot_timeout_seconds = power_cfg.boot_timeout_seconds;
    cfg.heartbeat_interval_seconds = power_cfg.heartbeat_interval_seconds;
    cfg.heartbeat_timeout_seconds = power_cfg.heartbeat_timeout_seconds;
    cfg.max_missed_heartbeats = power_cfg.max_missed_heartbeats;

    power_manager_ = std::make_unique<power::PowerManager>(cfg);
    return true;
}

void Application::handle_mic_pcm(const uart::Frame& frame) {
    audio_manager_->on_mic_frame(frame.payload);
    power_manager_->notify_activity();
}

void Application::handle_spk_pcm(const uart::Frame& frame) {
    // Not expected from ESP32, but handle gracefully
}

void Application::handle_ptt(const uart::Frame& frame) {
    if (frame.payload.size() >= 1) {
        bool pressed = frame.payload[0] == static_cast<uint8_t>(uart::PttState::PRESSED);
        ptt_pressed_ = pressed;
        power_manager_->notify_activity();

        log("info", std::string("PTT: ") + (pressed ? "PRESSED" : "RELEASED"));

        if (pressed) {
            // Start listening for speech
            if (current_mode_ == uart::OperatingMode::WALKIE_TALKIE) {
                // In walkie-talkie mode, STT runs continuously during PTT
            } else {
                // In AI mode, start a conversation turn
            }
        } else {
            // PTT released - process accumulated audio
            if (current_mode_ == uart::OperatingMode::WALKIE_TALKIE) {
                // Trigger STT finalization
            } else {
                // In AI mode, process the complete utterance
            }
        }
    }
}

void Application::handle_mode(const uart::Frame& frame) {
    if (frame.payload.size() >= 1) {
        uart::OperatingMode new_mode = static_cast<uart::OperatingMode>(frame.payload[0]);
        current_mode_ = new_mode;

        log("info", "Mode changed to: " + uart::operating_mode_to_string(new_mode));

        if (new_mode == uart::OperatingMode::WALKIE_TALKIE) {
            // Disable LLM in walkie-talkie mode
        } else {
            // Enable LLM in AI mode
        }
    }
}

void Application::handle_status(const uart::Frame& frame) {
    if (frame.payload.size() >= 1) {
        uart::StatusCode status = static_cast<uart::StatusCode>(frame.payload[0]);

        switch (status) {
            case uart::StatusCode::PONG:
                heartbeat_manager_->on_pong_received();
                break;
            case uart::StatusCode::READY:
                heartbeat_manager_->on_ready_received();
                power_manager_->notify_ready();
                break;
            case uart::StatusCode::SHUTDOWN_DONE:
                heartbeat_manager_->on_shutdown_done_received();
                power_manager_->notify_shutdown_done();
                break;
            case uart::StatusCode::ERROR:
                log("error", "ESP32 reported error");
                break;
            default:
                break;
        }
    }
}

void Application::handle_lora_rx(const uart::Frame& frame) {
    message_manager_->on_lora_rx(frame.payload);
}

void Application::handle_lora_tx_req(const uart::Frame& frame) {
    // Not expected from ESP32
}

void Application::handle_lora_tx_result(const uart::Frame& frame) {
    if (frame.payload.size() >= 1) {
        uart::LoraTxResult result = static_cast<uart::LoraTxResult>(frame.payload[0]);
        message_manager_->on_lora_tx_result(result);
    }
}

void Application::on_stt_result(const ai::stt::SttResult& result) {
    if (result.text.empty()) return;

    log("info", "STT: " + result.text + (result.is_final ? " [final]" : " [partial]"));

    if (!result.is_final) {
        return; // Wait for final result
    }

    power_manager_->notify_activity();

    // Check for emergency
    std::string emergency_category;
    if (emergency_manager_->is_emergency(result.text, emergency_category)) {
        log("warning", "Emergency detected: " + emergency_category);
        auto emg_response = emergency_manager_->process_query(result.text);
        on_emergency_response(emg_response);
        return;
    }

    // Process based on mode
    if (current_mode_ == uart::OperatingMode::WALKIE_TALKIE) {
        // Send text via LoRa
        send_lora_message(result.text, false);
    } else {
        // AI Mode: Process through LLM
        std::vector<ai::llm::LlmMessage> messages;
        messages.push_back({ai::llm::LlmMessage::Role::USER, result.text});

        llm_engine_->generate_async(messages, 0.7f, 0.9f, 512,
            [this](const ai::llm::LlmResult& llm_result) {
                on_llm_result(llm_result);
            });
    }
}

void Application::on_tts_result(const ai::tts::TtsResult& result) {
    if (result.success && !result.audio_data.empty()) {
        audio_manager_->on_tts_audio(result.audio_data.data(), result.audio_data.size());
    }
}

void Application::on_llm_result(const ai::llm::LlmResult& result) {
    if (!result.success) {
        log("error", "LLM generation failed: " + result.error_message);
        return;
    }

    log("info", "LLM: " + result.text);

    // Check if LLM wants to send a message
    // For now, always speak the response
    auto tts_result = tts_engine_->synthesize(result.text);
    if (tts_result.success) {
        audio_manager_->on_tts_audio(tts_result.audio_data.data(), tts_result.audio_data.size());
    }

    // TODO: Parse LLM response for message send intent
    // If LLM generates a structured message request, ask for confirmation
}

void Application::on_emergency_response(const emergency::EmergencyResponse& response) {
    log("warning", "Emergency response: " + response.guidance_text);

    // Speak the guidance
    auto tts_result = tts_engine_->synthesize(response.guidance_text);
    if (tts_result.success) {
        audio_manager_->on_tts_audio(tts_result.audio_data.data(), tts_result.audio_data.size());
    }

    // Send structured ALERT via LoRa (emergency messages don't need confirmation)
    if (!response.structured_alert.empty()) {
        // Parse and send as emergency
        // For now, just log
        log("info", "Emergency ALERT: " + response.structured_alert);
    }
}

bool Application::send_lora_message(const std::string& text, bool is_emergency) {
    if (!message_manager_) return false;

    std::string msg_id = message_manager_->request_send(text, is_emergency);

    // The message manager will handle sending via the callback
    // We need to set up the send callback properly
    return !msg_id.empty();
}

void Application::send_status(uart::StatusCode status, const std::vector<uint8_t>& extra_payload) {
    if (!uart_manager_) return;

    uint8_t seq = sequence_counter_++;
    auto frame_data = uart::FrameBuilder::build_status(status, seq, extra_payload);
    uart_manager_->send_raw(frame_data);
}

void Application::send_speaker_frame(const std::vector<uint8_t>& frame) {
    if (!uart_manager_) return;

    uint8_t seq = sequence_counter_++;
    auto frame_data = uart::FrameBuilder::build_pcm(uart::MessageType::SPK_PCM, seq, frame);
    uart_manager_->send_raw(frame_data);
}

void Application::log(const std::string& level, const std::string& message) {
    if (log_callback_) {
        log_callback_(level, message);
    } else {
        auto now = std::chrono::system_clock::now();
        auto time_t = std::chrono::system_clock::to_time_t(now);
        std::stringstream ss;
        ss << std::put_time(std::localtime(&time_t), "%H:%M:%S");
        std::cout << "[" << ss.str() << "] [" << level << "] " << message << std::endl;
    }
}

void Application::stt_processing_loop() {
    // STT is event-driven via callbacks
}

void Application::tts_processing_loop() {
    // TTS is event-driven via callbacks
}

void Application::main_processing_loop() {
    // Main loop for periodic tasks
    while (running_.load()) {
        // Process message queue
        if (message_manager_) {
            // message_manager_->process_send_queue(); // Not directly exposed
        }

        // Check power state
        if (power_manager_) {
            auto state = power_manager_->get_state();
            if (state == power::PowerManager::State::SHUTTING_DOWN) {
                log("info", "Shutdown in progress");
            }
        }

        std::this_thread::sleep_for(std::chrono::milliseconds(100));
    }
}

bool Application::is_stt_ready() const {
    return stt_engine_ && stt_engine_->is_ready();
}

bool Application::is_tts_ready() const {
    return tts_engine_ && tts_engine_->is_ready();
}

bool Application::is_llm_ready() const {
    return llm_engine_ && llm_engine_->is_ready();
}

bool Application::is_emergency_ready() const {
    return emergency_manager_ && emergency_manager_->is_enabled();
}

} // namespace void_link
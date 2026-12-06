#include "configuration.hpp"
#include <fstream>
#include <iostream>
#include <filesystem>

namespace void_link {

Configuration::Configuration(const std::string& config_path) : config_path_(config_path) {
    config_ = create_default();
    if (!config_path.empty()) {
        load(config_path);
    }
}

bool Configuration::load(const std::string& config_path) {
    config_path_ = config_path;
    std::ifstream file(config_path);
    if (!file.is_open()) {
        std::cerr << "Warning: Could not open config file: " << config_path << ", using defaults" << std::endl;
        return false;
    }

    try {
        nlohmann::json j;
        file >> j;

        parse_app(j);
        parse_uart(j);
        parse_audio(j);
        parse_stt(j);
        parse_tts(j);
        parse_llm(j);
        parse_vad(j);
        parse_emergency(j);
        parse_communication(j);
        parse_power(j);
        parse_simulator(j);

        return true;
    } catch (const std::exception& e) {
        std::cerr << "Error parsing config: " << e.what() << std::endl;
        return false;
    }
}

bool Configuration::save(const std::string& config_path) const {
    nlohmann::json j;

    j["application"]["name"] = config_.name;
    j["application"]["version"] = config_.version;
    j["application"]["log_level"] = config_.log_level;
    j["application"]["data_directory"] = config_.data_directory;
    j["application"]["config_directory"] = config_.config_directory;

    j["uart"]["device"] = config_.uart.device;
    j["uart"]["baud_rate"] = config_.uart.baud_rate;
    j["uart"]["data_bits"] = config_.uart.data_bits;
    j["uart"]["parity"] = config_.uart.parity;
    j["uart"]["stop_bits"] = config_.uart.stop_bits;
    j["uart"]["flow_control"] = config_.uart.flow_control;
    j["uart"]["read_timeout_ms"] = config_.uart.read_timeout_ms;
    j["uart"]["write_timeout_ms"] = config_.uart.write_timeout_ms;
    j["uart"]["max_payload_size"] = config_.uart.max_payload_size;

    j["audio"]["sample_rate"] = config_.audio.sample_rate;
    j["audio"]["channels"] = config_.audio.channels;
    j["audio"]["bit_depth"] = config_.audio.bit_depth;
    j["audio"]["frame_size_bytes"] = config_.audio.frame_size_bytes;
    j["audio"]["frame_duration_ms"] = config_.audio.frame_duration_ms;
    j["audio"]["buffer_duration_seconds"] = config_.audio.buffer_duration_seconds;
    j["audio"]["vad_enabled"] = config_.audio.vad_enabled;
    j["audio"]["vad_threshold"] = config_.audio.vad_threshold;

    j["stt"]["engine"] = config_.stt.engine;
    j["stt"]["model_path"] = config_.stt.model_path;
    j["stt"]["fallback_engine"] = config_.stt.fallback_engine;
    j["stt"]["fallback_model_path"] = config_.stt.fallback_model_path;
    j["stt"]["num_threads"] = config_.stt.num_threads;
    j["stt"]["sample_rate"] = config_.stt.sample_rate;
    j["stt"]["feature_dim"] = config_.stt.feature_dim;
    j["stt"]["enable_streaming"] = config_.stt.enable_streaming;

    j["tts"]["engine"] = config_.tts.engine;
    j["tts"]["model_path"] = config_.tts.model_path;
    j["tts"]["fallback_engine"] = config_.tts.fallback_engine;
    j["tts"]["sample_rate"] = config_.tts.sample_rate;
    j["tts"]["voice"] = config_.tts.voice;
    j["tts"]["length_scale"] = config_.tts.length_scale;
    j["tts"]["noise_scale"] = config_.tts.noise_scale;
    j["tts"]["noise_scale_w"] = config_.tts.noise_scale_w;

    j["llm"]["engine"] = config_.llm.engine;
    j["llm"]["model_path"] = config_.llm.model_path;
    j["llm"]["fallback_engine"] = config_.llm.fallback_engine;
    j["llm"]["fallback_model_path"] = config_.llm.fallback_model_path;
    j["llm"]["context_size"] = config_.llm.context_size;
    j["llm"]["max_tokens"] = config_.llm.max_tokens;
    j["llm"]["temperature"] = config_.llm.temperature;
    j["llm"]["top_p"] = config_.llm.top_p;
    j["llm"]["num_threads"] = config_.llm.num_threads;
    j["llm"]["use_npu"] = config_.llm.use_npu;

    j["vad"]["engine"] = config_.vad.engine;
    j["vad"]["model_path"] = config_.vad.model_path;
    j["vad"]["threshold"] = config_.vad.threshold;
    j["vad"]["min_speech_duration_ms"] = config_.vad.min_speech_duration_ms;
    j["vad"]["min_silence_duration_ms"] = config_.vad.min_silence_duration_ms;
    j["vad"]["sample_rate"] = config_.vad.sample_rate;

    j["emergency"]["knowledge_base_path"] = config_.emergency.knowledge_base_path;
    j["emergency"]["enabled"] = config_.emergency.enabled;
    j["emergency"]["categories"] = config_.emergency.categories;
    j["emergency"]["max_response_length"] = config_.emergency.max_response_length;
    j["emergency"]["safety_rules_strict"] = config_.emergency.safety_rules_strict;

    j["communication"]["lora_tx_timeout_ms"] = config_.communication.lora_tx_timeout_ms;
    j["communication"]["lora_ack_timeout_ms"] = config_.communication.lora_ack_timeout_ms;
    j["communication"]["max_retransmissions"] = config_.communication.max_retransmissions;
    j["communication"]["message_confirmation_required"] = config_.communication.message_confirmation_required;
    j["communication"]["emergency_alert_priority"] = config_.communication.emergency_alert_priority;

    j["power"]["inactivity_timeout_seconds"] = config_.power.inactivity_timeout_seconds;
    j["power"]["shutdown_grace_period_seconds"] = config_.power.shutdown_grace_period_seconds;
    j["power"]["boot_timeout_seconds"] = config_.power.boot_timeout_seconds;
    j["power"]["heartbeat_interval_seconds"] = config_.power.heartbeat_interval_seconds;
    j["power"]["heartbeat_timeout_seconds"] = config_.power.heartbeat_timeout_seconds;
    j["power"]["max_missed_heartbeats"] = config_.power.max_missed_heartbeats;

    j["simulator"]["enabled"] = config_.simulator.enabled;
    j["simulator"]["virtual_port"] = config_.simulator.virtual_port;
    j["simulator"]["latency_ms"] = config_.simulator.latency_ms;
    j["simulator"]["corruption_rate"] = config_.simulator.corruption_rate;

    std::ofstream file(config_path);
    if (!file.is_open()) {
        return false;
    }
    file << j.dump(4);
    return true;
}

AppConfig Configuration::create_default() {
    AppConfig cfg;
    return cfg;
}

void Configuration::parse_app(const nlohmann::json& j) {
    if (j.contains("application")) {
        auto& app = j["application"];
        config_.name = app.value("name", config_.name);
        config_.version = app.value("version", config_.version);
        config_.log_level = app.value("log_level", config_.log_level);
        config_.data_directory = app.value("data_directory", config_.data_directory);
        config_.config_directory = app.value("config_directory", config_.config_directory);
    }
}

void Configuration::parse_uart(const nlohmann::json& j) {
    if (j.contains("uart")) {
        auto& u = j["uart"];
        config_.uart.device = u.value("device", config_.uart.device);
        config_.uart.baud_rate = u.value("baud_rate", config_.uart.baud_rate);
        config_.uart.data_bits = u.value("data_bits", config_.uart.data_bits);
        config_.uart.parity = u.value("parity", config_.uart.parity);
        config_.uart.stop_bits = u.value("stop_bits", config_.uart.stop_bits);
        config_.uart.flow_control = u.value("flow_control", config_.uart.flow_control);
        config_.uart.read_timeout_ms = u.value("read_timeout_ms", config_.uart.read_timeout_ms);
        config_.uart.write_timeout_ms = u.value("write_timeout_ms", config_.uart.write_timeout_ms);
        config_.uart.max_payload_size = u.value("max_payload_size", config_.uart.max_payload_size);
    }
}

void Configuration::parse_audio(const nlohmann::json& j) {
    if (j.contains("audio")) {
        auto& a = j["audio"];
        config_.audio.sample_rate = a.value("sample_rate", config_.audio.sample_rate);
        config_.audio.channels = a.value("channels", config_.audio.channels);
        config_.audio.bit_depth = a.value("bit_depth", config_.audio.bit_depth);
        config_.audio.frame_size_bytes = a.value("frame_size_bytes", config_.audio.frame_size_bytes);
        config_.audio.frame_duration_ms = a.value("frame_duration_ms", config_.audio.frame_duration_ms);
        config_.audio.buffer_duration_seconds = a.value("buffer_duration_seconds", config_.audio.buffer_duration_seconds);
        config_.audio.vad_enabled = a.value("vad_enabled", config_.audio.vad_enabled);
        config_.audio.vad_threshold = a.value("vad_threshold", config_.audio.vad_threshold);
    }
}

void Configuration::parse_stt(const nlohmann::json& j) {
    if (j.contains("stt")) {
        auto& s = j["stt"];
        config_.stt.engine = s.value("engine", config_.stt.engine);
        config_.stt.model_path = s.value("model_path", config_.stt.model_path);
        config_.stt.fallback_engine = s.value("fallback_engine", config_.stt.fallback_engine);
        config_.stt.fallback_model_path = s.value("fallback_model_path", config_.stt.fallback_model_path);
        config_.stt.num_threads = s.value("num_threads", config_.stt.num_threads);
        config_.stt.sample_rate = s.value("sample_rate", config_.stt.sample_rate);
        config_.stt.feature_dim = s.value("feature_dim", config_.stt.feature_dim);
        config_.stt.enable_streaming = s.value("enable_streaming", config_.stt.enable_streaming);
    }
}

void Configuration::parse_tts(const nlohmann::json& j) {
    if (j.contains("tts")) {
        auto& t = j["tts"];
        config_.tts.engine = t.value("engine", config_.tts.engine);
        config_.tts.model_path = t.value("model_path", config_.tts.model_path);
        config_.tts.fallback_engine = t.value("fallback_engine", config_.tts.fallback_engine);
        config_.tts.sample_rate = t.value("sample_rate", config_.tts.sample_rate);
        config_.tts.voice = t.value("voice", config_.tts.voice);
        config_.tts.length_scale = t.value("length_scale", config_.tts.length_scale);
        config_.tts.noise_scale = t.value("noise_scale", config_.tts.noise_scale);
        config_.tts.noise_scale_w = t.value("noise_scale_w", config_.tts.noise_scale_w);
    }
}

void Configuration::parse_llm(const nlohmann::json& j) {
    if (j.contains("llm")) {
        auto& l = j["llm"];
        config_.llm.engine = l.value("engine", config_.llm.engine);
        config_.llm.model_path = l.value("model_path", config_.llm.model_path);
        config_.llm.fallback_engine = l.value("fallback_engine", config_.llm.fallback_engine);
        config_.llm.fallback_model_path = l.value("fallback_model_path", config_.llm.fallback_model_path);
        config_.llm.context_size = l.value("context_size", config_.llm.context_size);
        config_.llm.max_tokens = l.value("max_tokens", config_.llm.max_tokens);
        config_.llm.temperature = l.value("temperature", config_.llm.temperature);
        config_.llm.top_p = l.value("top_p", config_.llm.top_p);
        config_.llm.num_threads = l.value("num_threads", config_.llm.num_threads);
        config_.llm.use_npu = l.value("use_npu", config_.llm.use_npu);
    }
}

void Configuration::parse_vad(const nlohmann::json& j) {
    if (j.contains("vad")) {
        auto& v = j["vad"];
        config_.vad.engine = v.value("engine", config_.vad.engine);
        config_.vad.model_path = v.value("model_path", config_.vad.model_path);
        config_.vad.threshold = v.value("threshold", config_.vad.threshold);
        config_.vad.min_speech_duration_ms = v.value("min_speech_duration_ms", config_.vad.min_speech_duration_ms);
        config_.vad.min_silence_duration_ms = v.value("min_silence_duration_ms", config_.vad.min_silence_duration_ms);
        config_.vad.sample_rate = v.value("sample_rate", config_.vad.sample_rate);
    }
}

void Configuration::parse_emergency(const nlohmann::json& j) {
    if (j.contains("emergency")) {
        auto& e = j["emergency"];
        config_.emergency.knowledge_base_path = e.value("knowledge_base_path", config_.emergency.knowledge_base_path);
        config_.emergency.enabled = e.value("enabled", config_.emergency.enabled);
        if (e.contains("categories") && e["categories"].is_array()) {
            config_.emergency.categories = e["categories"].get<std::vector<std::string>>();
        }
        config_.emergency.max_response_length = e.value("max_response_length", config_.emergency.max_response_length);
        config_.emergency.safety_rules_strict = e.value("safety_rules_strict", config_.emergency.safety_rules_strict);
    }
}

void Configuration::parse_communication(const nlohmann::json& j) {
    if (j.contains("communication")) {
        auto& c = j["communication"];
        config_.communication.lora_tx_timeout_ms = c.value("lora_tx_timeout_ms", config_.communication.lora_tx_timeout_ms);
        config_.communication.lora_ack_timeout_ms = c.value("lora_ack_timeout_ms", config_.communication.lora_ack_timeout_ms);
        config_.communication.max_retransmissions = c.value("max_retransmissions", config_.communication.max_retransmissions);
        config_.communication.message_confirmation_required = c.value("message_confirmation_required", config_.communication.message_confirmation_required);
        config_.communication.emergency_alert_priority = c.value("emergency_alert_priority", config_.communication.emergency_alert_priority);
    }
}

void Configuration::parse_power(const nlohmann::json& j) {
    if (j.contains("power")) {
        auto& p = j["power"];
        config_.power.inactivity_timeout_seconds = p.value("inactivity_timeout_seconds", config_.power.inactivity_timeout_seconds);
        config_.power.shutdown_grace_period_seconds = p.value("shutdown_grace_period_seconds", config_.power.shutdown_grace_period_seconds);
        config_.power.boot_timeout_seconds = p.value("boot_timeout_seconds", config_.power.boot_timeout_seconds);
        config_.power.heartbeat_interval_seconds = p.value("heartbeat_interval_seconds", config_.power.heartbeat_interval_seconds);
        config_.power.heartbeat_timeout_seconds = p.value("heartbeat_timeout_seconds", config_.power.heartbeat_timeout_seconds);
        config_.power.max_missed_heartbeats = p.value("max_missed_heartbeats", config_.power.max_missed_heartbeats);
    }
}

void Configuration::parse_simulator(const nlohmann::json& j) {
    if (j.contains("simulator")) {
        auto& s = j["simulator"];
        config_.simulator.enabled = s.value("enabled", config_.simulator.enabled);
        config_.simulator.virtual_port = s.value("virtual_port", config_.simulator.virtual_port);
        config_.simulator.latency_ms = s.value("latency_ms", config_.simulator.latency_ms);
        config_.simulator.corruption_rate = s.value("corruption_rate", config_.simulator.corruption_rate);
    }
}

} // namespace void_link
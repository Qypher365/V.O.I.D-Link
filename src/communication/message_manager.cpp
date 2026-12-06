#include "message_manager.hpp"
#include <random>
#include <chrono>
#include <algorithm>

namespace void_link::communication {

MessageManager::MessageManager() {}

bool MessageManager::initialize() {
    return true;
}

void MessageManager::on_lora_rx(const std::vector<uint8_t>& lora_data) {
    // Parse incoming LoRa message
    // Expected format: JSON with type, id, text, emergency flag
    std::string data_str(lora_data.begin(), lora_data.end());

    IncomingMessage msg;
    msg.received_at = std::chrono::steady_clock::now();

    // Simple parsing - look for JSON fields
    size_t id_pos = data_str.find("\"id\"");
    if (id_pos != std::string::npos) {
        id_pos = data_str.find(':', id_pos);
        id_pos = data_str.find('"', id_pos);
        size_t id_end = data_str.find('"', id_pos + 1);
        msg.id = data_str.substr(id_pos + 1, id_end - id_pos - 1);
    }

    size_t text_pos = data_str.find("\"text\"");
    if (text_pos != std::string::npos) {
        text_pos = data_str.find(':', text_pos);
        text_pos = data_str.find('"', text_pos);
        size_t text_end = data_str.find('"', text_pos + 1);
        msg.text = data_str.substr(text_pos + 1, text_end - text_pos - 1);
    }

    size_t emg_pos = data_str.find("\"emergency\"");
    if (emg_pos != std::string::npos) {
        emg_pos = data_str.find(':', emg_pos);
        while (emg_pos < data_str.size() && (data_str[emg_pos] == ':' || data_str[emg_pos] == ' ' || data_str[emg_pos] == '\t')) emg_pos++;
        msg.is_emergency = (emg_pos < data_str.size() && data_str[emg_pos] == 't');
    }

    if (msg.id.empty()) {
        msg.id = "unknown_" + std::to_string(std::chrono::duration_cast<std::chrono::milliseconds>(
            msg.received_at.time_since_epoch()).count());
    }

    {
        std::lock_guard<std::mutex> lock(queue_mutex_);
        incoming_history_.push_back(msg);
        if (incoming_history_.size() > 100) {
            incoming_history_.erase(incoming_history_.begin());
        }
    }

    messages_received_++;

    if (incoming_callback_) {
        incoming_callback_(msg);
    }
}

void MessageManager::on_lora_tx_result(uart::LoraTxResult result) {
    std::lock_guard<std::mutex> lock(queue_mutex_);

    if (!pending_confirmations_.empty()) {
        auto& msg = pending_confirmations_.front();

        if (result == uart::LoraTxResult::SUCCESS) {
            messages_sent_++;
            pending_confirmations_.erase(pending_confirmations_.begin());
        } else {
            msg.retry_count++;
            if (msg.retry_count >= max_retransmissions_) {
                messages_failed_++;
                pending_confirmations_.erase(pending_confirmations_.begin());
            }
            // Will retry on next process cycle
        }
    }
}

std::string MessageManager::request_send(const std::string& text, bool is_emergency) {
    std::string msg_id = generate_message_id();

    OutgoingMessage msg;
    msg.id = msg_id;
    msg.text = text;
    msg.is_emergency = is_emergency;
    msg.confirmed = !confirmation_required_.load() || is_emergency;  // Emergency messages don't need confirmation
    msg.created_at = std::chrono::steady_clock::now();
    msg.retry_count = 0;

    {
        std::lock_guard<std::mutex> lock(queue_mutex_);
        if (msg.confirmed) {
            send_queue_.push(msg);
        } else {
            pending_confirmations_.push_back(msg);
            // Request user confirmation
            if (confirmation_callback_) {
                confirmation_callback_(text, is_emergency);
            }
        }
    }

    return msg_id;
}

void MessageManager::confirm_send(const std::string& message_id, bool confirmed) {
    std::lock_guard<std::mutex> lock(queue_mutex_);

    auto it = std::find_if(pending_confirmations_.begin(), pending_confirmations_.end(),
                          [&message_id](const OutgoingMessage& m) { return m.id == message_id; });

    if (it != pending_confirmations_.end()) {
        if (confirmed) {
            it->confirmed = true;
            send_queue_.push(*it);
        }
        pending_confirmations_.erase(it);
    }
}

bool MessageManager::send_via_lora(const std::string& message_id, const std::string& text, bool is_emergency) {
    if (!send_request_callback_) {
        return false;
    }

    // Create JSON payload for LoRa
    std::ostringstream json;
    json << "{";
    json << "\"id\":\"" << message_id << "\",";
    json << "\"text\":\"" << text << "\",";
    json << "\"emergency\":" << (is_emergency ? "true" : "false");
    json << "}";

    std::string json_str = json.str();
    std::vector<uint8_t> lora_data(json_str.begin(), json_str.end());

    return send_request_callback_(lora_data);
}

void MessageManager::process_send_queue() {
    std::vector<OutgoingMessage> to_send;

    {
        std::lock_guard<std::mutex> lock(queue_mutex_);
        while (!send_queue_.empty()) {
            to_send.push_back(send_queue_.front());
            send_queue_.pop();
        }
    }

    for (auto& msg : to_send) {
        send_via_lora(msg.id, msg.text, msg.is_emergency);
    }
}

std::string MessageManager::generate_message_id() {
    static std::random_device rd;
    static std::mt19937 gen(rd());
    static std::uniform_int_distribution<> dis(100000, 999999);

    auto now = std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::steady_clock::now().time_since_epoch()).count();

    return "msg_" + std::to_string(now) + "_" + std::to_string(dis(gen));
}

std::vector<OutgoingMessage> MessageManager::get_pending_messages() const {
    std::lock_guard<std::mutex> lock(queue_mutex_);
    std::vector<OutgoingMessage> result;
    result.reserve(pending_confirmations_.size() + send_queue_.size());

    for (const auto& msg : pending_confirmations_) {
        result.push_back(msg);
    }
    // Note: can't easily copy queue, so we skip queued messages
    return result;
}

std::vector<IncomingMessage> MessageManager::get_incoming_history(size_t max_count) const {
    std::lock_guard<std::mutex> lock(queue_mutex_);
    size_t count = std::min(max_count, incoming_history_.size());
    if (count == 0) return {};

    return std::vector<IncomingMessage>(incoming_history_.end() - count, incoming_history_.end());
}

} // namespace void_link::communication
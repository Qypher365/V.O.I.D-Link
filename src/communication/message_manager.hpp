#pragma once

#include "../uart/protocol.hpp"
#include <string>
#include <vector>
#include <functional>
#include <queue>
#include <mutex>
#include <atomic>
#include <chrono>
#include <optional>

namespace void_link::communication {

struct OutgoingMessage {
    std::string id;
    std::string text;
    bool is_emergency = false;
    bool confirmed = false;
    std::chrono::steady_clock::time_point created_at;
    int retry_count = 0;
};

struct IncomingMessage {
    std::string id;
    std::string text;
    bool is_emergency = false;
    std::chrono::steady_clock::time_point received_at;
};

class MessageManager {
public:
    using SendRequestCallback = std::function<bool(const std::vector<uint8_t>& lora_data)>;
    using IncomingMessageCallback = std::function<void(const IncomingMessage&)>;
    using ConfirmationRequestCallback = std::function<void(const std::string& message, bool is_emergency)>;

    MessageManager();
    ~MessageManager() = default;

    // Initialize
    bool initialize();

    // Set callbacks
    void set_send_request_callback(SendRequestCallback cb) { send_request_callback_ = std::move(cb); }
    void set_incoming_message_callback(IncomingMessageCallback cb) { incoming_callback_ = std::move(cb); }
    void set_confirmation_request_callback(ConfirmationRequestCallback cb) { confirmation_callback_ = std::move(cb); }

    // Handle incoming LoRa RX frame from UART
    void on_lora_rx(const std::vector<uint8_t>& lora_data);

    // Handle LoRa TX result from UART
    void on_lora_tx_result(uart::LoraTxResult result);

    // Request to send a message (from AI or user)
    // Returns message ID
    std::string request_send(const std::string& text, bool is_emergency = false);

    // User confirmation for pending message
    void confirm_send(const std::string& message_id, bool confirmed);

    // Get pending outgoing messages
    std::vector<OutgoingMessage> get_pending_messages() const;

    // Get message history
    std::vector<IncomingMessage> get_incoming_history(size_t max_count = 50) const;

    // Configuration
    void set_confirmation_required(bool required) { confirmation_required_ = required; }
    void set_max_retransmissions(int max) { max_retransmissions_ = max; }
    void set_tx_timeout(std::chrono::milliseconds timeout) { tx_timeout_ = timeout; }

private:
    // Send message via LoRa (through UART)
    bool send_via_lora(const std::string& message_id, const std::string& text, bool is_emergency);

    // Process send queue
    void process_send_queue();

    // Generate message ID
    std::string generate_message_id();

    // Callbacks
    SendRequestCallback send_request_callback_;
    IncomingMessageCallback incoming_callback_;
    ConfirmationRequestCallback confirmation_callback_;

    // Queues
    mutable std::mutex queue_mutex_;
    std::queue<OutgoingMessage> send_queue_;
    std::vector<OutgoingMessage> pending_confirmations_;
    std::vector<IncomingMessage> incoming_history_;

    // Configuration
    std::atomic<bool> confirmation_required_{true};
    std::atomic<int> max_retransmissions_{3};
    std::chrono::milliseconds tx_timeout_{5000};

    // Statistics
    std::atomic<size_t> messages_sent_{0};
    std::atomic<size_t> messages_received_{0};
    std::atomic<size_t> messages_failed_{0};
};

} // namespace void_link::communication
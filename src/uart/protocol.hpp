#pragma once

#include <cstdint>
#include <vector>
#include <string>
#include <optional>
#include <functional>

namespace void_link::uart {

constexpr uint8_t SYNC_BYTE_1 = 0xAA;
constexpr uint8_t SYNC_BYTE_2 = 0x55;
constexpr size_t SYNC_SIZE = 2;
constexpr size_t HEADER_SIZE = 4;
constexpr size_t CRC_SIZE = 2;
constexpr size_t MAX_PAYLOAD_SIZE = 2048;
constexpr size_t MAX_FRAME_SIZE = SYNC_SIZE + HEADER_SIZE + MAX_PAYLOAD_SIZE + CRC_SIZE;

enum class MessageType : uint8_t {
    MIC_PCM       = 0x01,
    SPK_PCM       = 0x02,
    PTT           = 0x03,
    MODE          = 0x04,
    STATUS        = 0x05,
    LORA_RX       = 0x10,
    LORA_TX_REQ   = 0x11,
    LORA_TX_RESULT = 0x12,
    UNKNOWN       = 0xFF
};

enum class StatusCode : uint8_t {
    PING          = 0x01,
    PONG          = 0x02,
    READY         = 0x03,
    SHUTDOWN_REQ  = 0x04,
    SHUTDOWN_DONE = 0x05,
    ERROR         = 0x06,
    UNKNOWN       = 0xFF
};

enum class PttState : uint8_t {
    RELEASED = 0x00,
    PRESSED  = 0x01
};

enum class OperatingMode : uint8_t {
    WALKIE_TALKIE = 0x00,
    AI_MODE       = 0x01
};

enum class LoraTxResult : uint8_t {
    SUCCESS = 0x00,
    TIMEOUT = 0x01,
    NACK    = 0x02,
    ERROR   = 0xFF
};

struct Frame {
    MessageType type = MessageType::UNKNOWN;
    uint8_t sequence = 0;
    std::vector<uint8_t> payload;
    uint16_t crc = 0;
    bool valid = false;

    Frame() = default;
    Frame(MessageType t, uint8_t seq, const std::vector<uint8_t>& p)
        : type(t), sequence(seq), payload(p) {}
};

class Crc16 {
public:
    static constexpr uint16_t POLYNOMIAL = 0x1021;
    static constexpr uint16_t INITIAL_VALUE = 0xFFFF;

    static uint16_t calculate(const uint8_t* data, size_t length, uint16_t initial = INITIAL_VALUE);
    static uint16_t calculate(const std::vector<uint8_t>& data, uint16_t initial = INITIAL_VALUE);
    static bool verify(const uint8_t* data, size_t length, uint16_t expected_crc);
    static bool self_test();
};

class FrameBuilder {
public:
    static std::vector<uint8_t> build(MessageType type, uint8_t sequence, const std::vector<uint8_t>& payload);
    static std::vector<uint8_t> build_status(StatusCode status, uint8_t sequence = 0, const std::vector<uint8_t>& extra_payload = {});
    static std::vector<uint8_t> build_pcm(MessageType pcm_type, uint8_t sequence, const std::vector<uint8_t>& pcm_data);
    static std::vector<uint8_t> build_ptt(PttState state, uint8_t sequence);
    static std::vector<uint8_t> build_mode(OperatingMode mode, uint8_t sequence);
    static std::vector<uint8_t> build_lora_rx(uint8_t sequence, const std::vector<uint8_t>& lora_data);
    static std::vector<uint8_t> build_lora_tx_req(uint8_t sequence, const std::vector<uint8_t>& lora_data);
    static std::vector<uint8_t> build_lora_tx_result(uint8_t sequence, LoraTxResult result);
};

std::string message_type_to_string(MessageType type);
std::string status_code_to_string(StatusCode code);
std::string ptt_state_to_string(PttState state);
std::string operating_mode_to_string(OperatingMode mode);
std::string lora_tx_result_to_string(LoraTxResult result);

} // namespace void_link::uart
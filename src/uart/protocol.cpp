#include "protocol.hpp"
#include <algorithm>
#include <cstring>

namespace void_link::uart {

// CRC-16/CCITT-FALSE lookup table
static const uint16_t CRC_TABLE[256] = {
    0x0000, 0x1021, 0x2042, 0x3063, 0x4084, 0x50A5, 0x60C6, 0x70E7,
    0x8108, 0x9129, 0xA14A, 0xB16B, 0xC18C, 0xD1AD, 0xE1CE, 0xF1EF,
    0x1231, 0x0210, 0x3273, 0x2252, 0x52B5, 0x4294, 0x72F7, 0x62D6,
    0x9339, 0x8318, 0xB37B, 0xA35A, 0xD3DD, 0xC3FC, 0xF39F, 0xE3BE,
    0x2462, 0x3443, 0x0420, 0x1401, 0x64E6, 0x74C7, 0x44A4, 0x5485,
    0xA56A, 0xB54B, 0x8528, 0x9509, 0xE5EE, 0xF5CF, 0xC5AC, 0xD58D,
    0x3653, 0x2672, 0x1611, 0x0630, 0x76D7, 0x66F6, 0x5695, 0x46B4,
    0xB75B, 0xA77A, 0x9719, 0x8738, 0xF7FF, 0xE7DE, 0xD7BD, 0xC79C,
    0x48C4, 0x58E5, 0x6886, 0x78A7, 0x0840, 0x1861, 0x2802, 0x3823,
    0xC9CC, 0xD9ED, 0xE98E, 0xF9AF, 0x8948, 0x9969, 0xA90A, 0xB92B,
    0x5AF5, 0x4AD4, 0x7AB7, 0x6A96, 0x1A71, 0x0A50, 0x3A33, 0x2A12,
    0xDBFD, 0xCBDC, 0xFBBF, 0xEB9E, 0x9B79, 0x8B58, 0xBB3B, 0xAB1A,
    0x6CA6, 0x7C87, 0x4CE4, 0x5CC5, 0x2C22, 0x3C03, 0x0C60, 0x1C41,
    0xEDAE, 0xFD8F, 0xCDEC, 0xDDCD, 0xAD2A, 0xBD0B, 0x8D68, 0x9D49,
    0x7E97, 0x6EB6, 0x5ED5, 0x4EF4, 0x3E13, 0x2E32, 0x1E51, 0x0E70,
    0xFF9F, 0xEFBE, 0xDFDD, 0xCFFC, 0xBF1B, 0xAF3A, 0x9F59, 0x8F78,
    0x9188, 0x81A9, 0xB1CA, 0xA1EB, 0xD10C, 0xC12D, 0xF14E, 0xE16F,
    0x1080, 0x00A1, 0x30C2, 0x20E3, 0x5004, 0x4025, 0x7046, 0x6067,
    0x83B9, 0x9398, 0xA3FB, 0xB3DA, 0xC31D, 0xD33C, 0xE35F, 0xF37E,
    0x02B1, 0x1290, 0x22F3, 0x32D2, 0x4215, 0x5234, 0x6257, 0x7276,
    0xB5EA, 0xA5CB, 0x95A8, 0x8589, 0xF54E, 0xE56F, 0xD50C, 0xC52D,
    0x34E2, 0x24C3, 0x14A0, 0x0481, 0x7466, 0x6447, 0x5424, 0x4405,
    0xA7DB, 0xB7FA, 0x8799, 0x97B8, 0xE75F, 0xF77E, 0xC71D, 0xD73C,
    0x26D3, 0x36F2, 0x0691, 0x16B0, 0x6657, 0x7676, 0x4615, 0x5634,
    0xD94C, 0xC96D, 0xF90E, 0xE92F, 0x99C8, 0x89E9, 0xB98A, 0xA9AB,
    0x5844, 0x4865, 0x7806, 0x6827, 0x18C0, 0x08E1, 0x3882, 0x28A3,
    0xCB7D, 0xDB5C, 0xEB3F, 0xFB1E, 0x8BFB, 0x9BDA, 0xABB9, 0xBB98,
    0x4A75, 0x5A54, 0x6A37, 0x7A16, 0x0AF1, 0x1AD0, 0x2AB3, 0x3A92,
    0xFD2E, 0xED0F, 0xDD6C, 0xCD4D, 0xBDAA, 0xAD8B, 0x9DE8, 0x8DC9,
    0x7C26, 0x6C07, 0x5C64, 0x4C45, 0x3CA2, 0x2C83, 0x1CE0, 0x0CC1,
    0xEF1F, 0xFF3E, 0xCF5D, 0xDF7C, 0xAF9B, 0xBFBA, 0x8FD9, 0x9FF8,
    0x6E17, 0x7E36, 0x4E55, 0x5E74, 0x2E93, 0x3EB2, 0x0ED1, 0x1EF0
};

uint16_t Crc16::calculate(const uint8_t* data, size_t length, uint16_t initial) {
    uint16_t crc = initial;
    for (size_t i = 0; i < length; ++i) {
        crc = (crc << 8) ^ CRC_TABLE[((crc >> 8) ^ data[i]) & 0xFF];
    }
    return crc;
}

uint16_t Crc16::calculate(const std::vector<uint8_t>& data, uint16_t initial) {
    return calculate(data.data(), data.size(), initial);
}

bool Crc16::verify(const uint8_t* data, size_t length, uint16_t expected_crc) {
    return calculate(data, length) == expected_crc;
}

bool Crc16::self_test() {
    const char* test_data = "123456789";
    uint16_t result = calculate(reinterpret_cast<const uint8_t*>(test_data), 9);
    return result == 0x29B1;
}

FrameParser::FrameParser(size_t max_payload_size) : max_payload_size_(max_payload_size) {
    buffer_.reserve(MAX_FRAME_SIZE);
}

                consumed++;
                break;
            }
            case ParseState::SYNC_2: {
                if (data[consumed] == SYNC_BYTE_2) {
                    buffer_.push_back(data[consumed]);
                    state_ = ParseState::HEADER;
                    expected_header_bytes_ = 4; // TYPE + SEQ + LENGTH (2 bytes)
                } else if (data[consumed] == SYNC_BYTE_1) {
                    // Stay in SYNC_2, buffer already has first SYNC_BYTE_1
                    buffer_[0] = data[consumed];
                } else {
                    // Not a sync sequence, restart
                    state_ = ParseState::SYNC_1;
                    continue; // Don't consume, re-evaluate this byte
                }
                consumed++;
                break;
            }
            case ParseState::HEADER: {
                size_t needed = expected_header_bytes_;
                size_t available = length - consumed;
                size_t to_copy = std::min(needed, available);

                buffer_.insert(buffer_.end(), data + consumed, data + consumed + to_copy);
                consumed += to_copy;
                expected_header_bytes_ -= to_copy;

                if (expected_header_bytes_ == 0) {
                    // Full header received: TYPE(1) + SEQ(1) + LENGTH(2)
                    if (buffer_.size() >= SYNC_SIZE + 4) {
                        current_frame_.type = static_cast<MessageType>(buffer_[SYNC_SIZE]);
                        current_frame_.sequence = buffer_[SYNC_SIZE + 1];
                        uint16_t payload_len = static_cast<uint16_t>(buffer_[SYNC_SIZE + 2]) |
                                               (static_cast<uint16_t>(buffer_[SYNC_SIZE + 3]) << 8);

                        if (payload_len > max_payload_size_) {
                            // Invalid length, discard and resync
                            state_ = ParseState::SYNC_1;
                            buffer_.clear();
                        } else {
                            expected_payload_bytes_ = payload_len;
                            current_frame_.payload.clear();
                            current_frame_.payload.reserve(payload_len);
                            state_ = payload_len > 0 ? ParseState::PAYLOAD : ParseState::CRC;
                        }
                    } else {
                        state_ = ParseState::SYNC_1;
                        buffer_.clear();
                    }
                }
                break;
            }
            case ParseState::PAYLOAD: {
                size_t needed = expected_payload_bytes_;
                size_t available = length - consumed;
                size_t to_copy = std::min(needed, available);

                current_frame_.payload.insert(current_frame_.payload.end(),
                                              data + consumed, data + consumed + to_copy);
                consumed += to_copy;
                expected_payload_bytes_ -= to_copy;

                if (expected_payload_bytes_ == 0) {
                    state_ = ParseState::CRC;
                }
                break;
            }
            case ParseState::CRC: {
                if (consumed + 1 < length) {
                    current_frame_.crc = static_cast<uint16_t>(data[consumed]) |
                                        (static_cast<uint16_t>(data[consumed + 1]) << 8);
                    consumed += 2;

                    // Verify CRC over TYPE + SEQ + LENGTH + PAYLOAD
                    size_t crc_data_start = SYNC_SIZE;
                    size_t crc_data_len = 4 + current_frame_.payload.size();
                    if (Crc16::verify(buffer_.data() + crc_data_start, crc_data_len, current_frame_.crc)) {
                        current_frame_.valid = true;
                        frames.push_back(current_frame_);
                    }
                    // Regardless of CRC validity, move to next frame
                    state_ = ParseState::SYNC_1;
                    buffer_.clear();
                } else {
                    // Need more bytes for CRC
                    break;
                }
                break;
            }
        }
    }

    return frames;
}



std::vector<uint8_t> FrameBuilder::build(MessageType type, uint8_t sequence, const std::vector<uint8_t>& payload) {
    if (payload.size() > MAX_PAYLOAD_SIZE) {
        return {};
    }

    std::vector<uint8_t> frame;
    frame.reserve(SYNC_SIZE + HEADER_SIZE + payload.size() + CRC_SIZE);

    // Sync bytes
    frame.push_back(SYNC_BYTE_1);
    frame.push_back(SYNC_BYTE_2);

    // Type
    frame.push_back(static_cast<uint8_t>(type));

    // Sequence
    frame.push_back(sequence);

    // Length (little-endian)
    uint16_t len = static_cast<uint16_t>(payload.size());
    frame.push_back(static_cast<uint8_t>(len & 0xFF));
    frame.push_back(static_cast<uint8_t>((len >> 8) & 0xFF));

    // Payload
    frame.insert(frame.end(), payload.begin(), payload.end());

    // CRC (big-endian) over TYPE + SEQ + LENGTH + PAYLOAD
    uint16_t crc = Crc16::calculate(frame.data() + SYNC_SIZE, HEADER_SIZE + payload.size());
    frame.push_back(static_cast<uint8_t>((crc >> 8) & 0xFF));  // High byte first (big-endian)
    frame.push_back(static_cast<uint8_t>(crc & 0xFF));         // Low byte

    return frame;
}

std::vector<uint8_t> FrameBuilder::build_status(StatusCode status, uint8_t sequence, const std::vector<uint8_t>& extra_payload) {
    std::vector<uint8_t> payload;
    payload.push_back(static_cast<uint8_t>(status));
    payload.insert(payload.end(), extra_payload.begin(), extra_payload.end());
    return build(MessageType::STATUS, sequence, payload);
}

std::vector<uint8_t> FrameBuilder::build_pcm(MessageType pcm_type, uint8_t sequence, const std::vector<uint8_t>& pcm_data) {
    return build(pcm_type, sequence, pcm_data);
}

std::vector<uint8_t> FrameBuilder::build_ptt(PttState state, uint8_t sequence) {
    std::vector<uint8_t> payload = { static_cast<uint8_t>(state) };
    return build(MessageType::PTT, sequence, payload);
}

std::vector<uint8_t> FrameBuilder::build_mode(OperatingMode mode, uint8_t sequence) {
    std::vector<uint8_t> payload = { static_cast<uint8_t>(mode) };
    return build(MessageType::MODE, sequence, payload);
}

std::vector<uint8_t> FrameBuilder::build_lora_rx(uint8_t sequence, const std::vector<uint8_t>& lora_data) {
    return build(MessageType::LORA_RX, sequence, lora_data);
}

std::vector<uint8_t> FrameBuilder::build_lora_tx_req(uint8_t sequence, const std::vector<uint8_t>& lora_data) {
    return build(MessageType::LORA_TX_REQ, sequence, lora_data);
}

std::vector<uint8_t> FrameBuilder::build_lora_tx_result(uint8_t sequence, LoraTxResult result) {
    std::vector<uint8_t> payload = { static_cast<uint8_t>(result) };
    return build(MessageType::LORA_TX_RESULT, sequence, payload);
}

std::string message_type_to_string(MessageType type) {
    switch (type) {
        case MessageType::MIC_PCM: return "MIC_PCM";
        case MessageType::SPK_PCM: return "SPK_PCM";
        case MessageType::PTT: return "PTT";
        case MessageType::MODE: return "MODE";
        case MessageType::STATUS: return "STATUS";
        case MessageType::LORA_RX: return "LORA_RX";
        case MessageType::LORA_TX_REQ: return "LORA_TX_REQ";
        case MessageType::LORA_TX_RESULT: return "LORA_TX_RESULT";
        default: return "UNKNOWN(0x" + std::to_string(static_cast<uint8_t>(type)) + ")";
    }
}

std::string status_code_to_string(StatusCode code) {
    switch (code) {
        case StatusCode::PING: return "PING";
        case StatusCode::PONG: return "PONG";
        case StatusCode::READY: return "READY";
        case StatusCode::SHUTDOWN_REQ: return "SHUTDOWN_REQ";
        case StatusCode::SHUTDOWN_DONE: return "SHUTDOWN_DONE";
        case StatusCode::ERROR: return "ERROR";
        default: return "UNKNOWN(0x" + std::to_string(static_cast<uint8_t>(code)) + ")";
    }
}

std::string ptt_state_to_string(PttState state) {
    switch (state) {
        case PttState::RELEASED: return "RELEASED";
        case PttState::PRESSED: return "PRESSED";
        default: return "UNKNOWN";
    }
}

std::string operating_mode_to_string(OperatingMode mode) {
    switch (mode) {
        case OperatingMode::WALKIE_TALKIE: return "WALKIE_TALKIE";
        case OperatingMode::AI_MODE: return "AI_MODE";
        default: return "UNKNOWN";
    }
}

std::string lora_tx_result_to_string(LoraTxResult result) {
    switch (result) {
        case LoraTxResult::SUCCESS: return "SUCCESS";
        case LoraTxResult::TIMEOUT: return "TIMEOUT";
        case LoraTxResult::NACK: return "NACK";
        case LoraTxResult::ERROR: return "ERROR";
        default: return "UNKNOWN";
    }
}

} // namespace void_link::uart
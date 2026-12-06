#include "frame_parser.hpp"
#include <algorithm>
#include <iostream>

namespace void_link::uart {

FrameParser::FrameParser(size_t max_payload_size) : max_payload_size_(max_payload_size) {
    buffer_.reserve(MAX_FRAME_SIZE);
}

void FrameParser::feed(const uint8_t* data, size_t length) {
    for (size_t i = 0; i < length; ++i) {
        uint8_t b = data[i];

        switch (state_) {
            case ParseState::SYNC_1:
                if (b == SYNC_BYTE_1) {
                    buffer_.clear();
                    buffer_.push_back(b);
                    state_ = ParseState::SYNC_2;
                }
                break;
            case ParseState::SYNC_2:
                if (b == SYNC_BYTE_2) {
                    buffer_.push_back(b);
                    state_ = ParseState::HEADER;
                } else if (b != SYNC_BYTE_1) {
                    state_ = ParseState::SYNC_1;
                }
                break;
            case ParseState::HEADER:
                buffer_.push_back(b);
                if (buffer_.size() == SYNC_SIZE + HEADER_SIZE) {
                    current_frame_.type = static_cast<MessageType>(buffer_[SYNC_SIZE]);
                    current_frame_.sequence = buffer_[SYNC_SIZE + 1];
                    uint16_t len = static_cast<uint16_t>(buffer_[SYNC_SIZE + 2]) | (static_cast<uint16_t>(buffer_[SYNC_SIZE + 3]) << 8);
                    if (len > max_payload_size_) {
                        state_ = ParseState::SYNC_1;
                    } else {
                        expected_payload_bytes_ = len;
                        current_frame_.payload.clear();
                        state_ = (len > 0) ? ParseState::PAYLOAD : ParseState::CRC;
                    }
                }
                break;
            case ParseState::PAYLOAD:
                current_frame_.payload.push_back(b);
                if (current_frame_.payload.size() == expected_payload_bytes_) {
                    state_ = ParseState::CRC;
                    buffer_.push_back(b); // Keep for CRC calculation
                }
                break;
            case ParseState::CRC:
                buffer_.push_back(b);
                if (buffer_.size() == SYNC_SIZE + HEADER_SIZE + expected_payload_bytes_ + CRC_SIZE) {
                    uint16_t received_crc = (buffer_[buffer_.size()-2] << 8) | buffer_[buffer_.size()-1];
                    if (Crc16::verify(buffer_.data() + SYNC_SIZE, HEADER_SIZE + expected_payload_bytes_, received_crc)) {
                        current_frame_.valid = true;
                        current_frame_.crc = received_crc;
                        frames_parsed_++;
                        if (frame_callback_) frame_callback_(current_frame_);
                    } else {
                        crc_errors_++;
                        if (error_callback_) error_callback_("CRC Error");
                    }
                    state_ = ParseState::SYNC_1;
                }
                break;
        }
    }
}

void FrameParser::feed(const std::vector<uint8_t>& data) { feed(data.data(), data.size()); }
void FrameParser::reset() { state_ = ParseState::SYNC_1; buffer_.clear(); }

} // namespace void_link::uart
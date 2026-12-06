#pragma once

#include "protocol.hpp"
#include <vector>
#include <functional>

namespace void_link::uart {

using FrameCallback = std::function<void(const Frame&)>;
using ErrorCallback = std::function<void(const std::string&)>;

class FrameParser {
public:
    explicit FrameParser(size_t max_payload_size = MAX_PAYLOAD_SIZE);

    void feed(const uint8_t* data, size_t length);
    void feed(const std::vector<uint8_t>& data);

    void set_frame_callback(FrameCallback cb) { frame_callback_ = std::move(cb); }
    void set_error_callback(ErrorCallback cb) { error_callback_ = std::move(cb); }

    void reset();

    size_t frames_parsed() const { return frames_parsed_; }
    size_t crc_errors() const { return crc_errors_; }

private:
    enum class ParseState { SYNC_1, SYNC_2, HEADER, PAYLOAD, CRC };
    ParseState state_ = ParseState::SYNC_1;
    std::vector<uint8_t> buffer_;
    Frame current_frame_;
    size_t max_payload_size_;
    size_t expected_payload_bytes_ = 0;

    FrameCallback frame_callback_;
    ErrorCallback error_callback_;

    size_t frames_parsed_ = 0;
    size_t crc_errors_ = 0;
};

} // namespace void_link::uart
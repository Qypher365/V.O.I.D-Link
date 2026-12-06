#include "../src/uart/protocol.hpp"
#include <iostream>
#include <cassert>

using namespace void_link::uart;

void test_crc() {
    std::cout << "Testing CRC..." << std::endl;
    assert(Crc16::self_test());
    std::cout << "  ✓ Passed" << std::endl;
}

void test_frame_builder() {
    std::cout << "Testing frame builder..." << std::endl;
    std::vector<uint8_t> payload = {0x01, 0x02, 0x03};
    auto frame_bytes = FrameBuilder::build(MessageType::MIC_PCM, 1, payload);

    FrameParser parser;
    auto frames = parser.feed(frame_bytes);
    assert(frames.size() == 1);
    assert(frames[0].valid);
    assert(frames[0].type == MessageType::MIC_PCM);
    assert(frames[0].payload == payload);
    std::cout << "  ✓ Passed" << std::endl;
}

int main() {
    test_crc();
    test_frame_builder();
    std::cout << "All protocol tests passed!" << std::endl;
    return 0;
}
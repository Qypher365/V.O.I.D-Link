#include "../src/audio/pcm_buffer.hpp"
#include <iostream>
#include <cassert>

using namespace void_link::audio;

void test_pcm_buffer() {
    std::cout << "Testing PCM buffer..." << std::endl;
    PcmBuffer buf(1024); // 512 samples

    assert(buf.empty());
    assert(buf.capacity_samples() == 512);

    std::vector<int16_t> write_data = {1, 2, 3, 4, 5};
    size_t written = buf.write(write_data);
    assert(written == 5);
    assert(!buf.empty());
    assert(buf.available_samples() == 5);

    std::vector<int16_t> read_data(5);
    size_t read = buf.read(read_data, 5);
    assert(read == 5);
    assert(read_data == write_data);
    assert(buf.empty());

    std::cout << "  ✓ Passed" << std::endl;
}

int main() {
    test_pcm_buffer();
    std::cout << "All audio tests passed!" << std::endl;
    return 0;
}
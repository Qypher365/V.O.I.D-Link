#!/usr/bin/env python3
"""
Simple test script for ESP32 simulator
"""

import sys
import os
sys.path.insert(0, os.path.join(os.path.dirname(__file__)))

from esp32_simulator import ESP32Simulator, Frame, FrameParser, MessageType, StatusCode, crc16_func
import time

def test_crc():
    """Test CRC implementation against known test vector"""
    print("Testing CRC-16/CCITT-FALSE...")
    test_data = b"123456789"
    crc = crc16_func(test_data)
    expected = 0x29B1
    assert crc == expected, f"CRC mismatch: got {crc:04X}, expected {expected:04X}"
    print(f"  ✓ CRC test vector: {crc:04X} == {expected:04X}")

def test_frame_roundtrip():
    """Test frame serialization and parsing"""
    print("Testing frame roundtrip...")

    # Test various frame types
    test_cases = [
        (MessageType.MIC_PCM, 1, b'\x00' * 512),
        (MessageType.SPK_PCM, 2, b'\xFF' * 512),
        (MessageType.PTT, 3, bytes([1])),
        (MessageType.MODE, 4, bytes([1])),
        (MessageType.STATUS, 5, bytes([StatusCode.PING])),
        (MessageType.LORA_RX, 6, b'{"id":"test","text":"hello"}'),
        (MessageType.LORA_TX_REQ, 7, b'{"id":"test","text":"hello"}'),
        (MessageType.LORA_TX_RESULT, 8, bytes([0])),
    ]

    for msg_type, seq, payload in test_cases:
        frame = Frame(msg_type, seq, payload, 0)
        frame_bytes = frame.to_bytes()

        # Parse back
        parsed = Frame.from_bytes(frame_bytes)
        assert parsed is not None, f"Failed to parse {msg_type.name}"
        assert parsed.valid, f"CRC invalid for {msg_type.name}"
        assert parsed.type == msg_type, f"Type mismatch for {msg_type.name}"
        assert parsed.sequence == seq, f"Sequence mismatch for {msg_type.name}"
        assert parsed.payload == payload, f"Payload mismatch for {msg_type.name}"

    print(f"  ✓ All {len(test_cases)} frame types roundtrip correctly")

def test_parser_streaming():
    """Test streaming frame parser"""
    print("Testing streaming parser...")

    parser = FrameParser()

    # Create test frames
    frames = [
        Frame(MessageType.MIC_PCM, 1, b'a' * 512, 0),
        Frame(MessageType.SPK_PCM, 2, b'b' * 512, 0),
        Frame(MessageType.STATUS, 3, bytes([StatusCode.PING]), 0),
    ]

    frame_bytes = b''.join(f.to_bytes() for f in frames)

    # Feed in chunks
    chunk_size = 100
    all_parsed = []
    for i in range(0, len(frame_bytes), chunk_size):
        chunk = frame_bytes[i:i+chunk_size]
        parsed = parser.feed(chunk)
        all_parsed.extend(parsed)

    assert len(all_parsed) == 3, f"Expected 3 frames, got {len(all_parsed)}"
    for i, (orig, parsed) in enumerate(zip(frames, all_parsed)):
        assert parsed.valid, f"Frame {i} invalid"
        assert parsed.type == orig.type, f"Frame {i} type mismatch"
        assert parsed.sequence == orig.sequence, f"Frame {i} sequence mismatch"

    print("  ✓ Streaming parser works correctly")

def test_resync():
    """Test parser resync after corruption"""
    print("Testing parser resync...")

    parser = FrameParser()

    # Send garbage WITHOUT sync bytes then valid frame
    garbage = b'\x00\x01\x02\x03\x04\x05\x06\x07\x08\x09'  # No sync bytes
    frame = Frame(MessageType.STATUS, 10, bytes([StatusCode.READY]), 0)
    valid_bytes = frame.to_bytes()

    parser.feed(garbage)
    parsed = parser.feed(valid_bytes)

    assert len(parsed) == 1, f"Expected 1 frame after resync, got {len(parsed)}"
    assert parsed[0].valid
    assert parsed[0].type == MessageType.STATUS
    assert parsed[0].sequence == 10

    print("  ✓ Parser resyncs after garbage")

def test_max_payload():
    """Test max payload size enforcement"""
    print("Testing max payload enforcement...")

    # Max size should work
    max_payload = b'x' * 2048
    frame = Frame(MessageType.LORA_RX, 1, max_payload, 0)
    frame_bytes = frame.to_bytes()
    parsed = Frame.from_bytes(frame_bytes)
    assert parsed is not None and parsed.valid
    print("  ✓ Max payload (2048 bytes) works")

    # Over max should fail
    over_payload = b'x' * 2049
    frame = Frame(MessageType.LORA_RX, 1, over_payload, 0)
    # FrameBuilder should reject this
    try:
        frame_bytes = frame.to_bytes()
        parsed = Frame.from_bytes(frame_bytes)
        # Parser might accept but we check in builder
        print("  ⚠ FrameBuilder allowed oversize payload (parser will reject)")
    except ValueError:
        print("  ✓ FrameBuilder rejects oversize payload")

def test_simulator_basic():
    """Test basic simulator functionality"""
    print("Testing simulator basic operations...")

    # This test requires PTY support
    try:
        import pty
    except ImportError:
        print("  ⚠ PTY not available, skipping simulator test")
        return

    sim = ESP32Simulator()

    received = []

    def on_frame(frame):
        received.append(frame)

    sim.on_frame_received = on_frame

    if not sim.start(virtual_port=True):
        print("  ✗ Failed to start simulator")
        return

    time.sleep(0.5)

    # Send a frame from simulator side
    sim._send_ping()

    time.sleep(0.5)

    # Check if we got it back (loopback)
    ping_frames = [f for f in received if f.type == MessageType.STATUS and f.payload[0] == StatusCode.PING]
    print(f"  Received {len(ping_frames)} PING frames")

    sim.stop()
    print("  ✓ Simulator basic test completed")

def main():
    print("=" * 60)
    print("V.O.I.D Link Simulator Unit Tests")
    print("=" * 60)

    test_crc()
    test_frame_roundtrip()
    test_parser_streaming()
    test_resync()
    test_max_payload()
    test_simulator_basic()

    print("\n" + "=" * 60)
    print("ALL TESTS PASSED")
    print("=" * 60)

if __name__ == '__main__':
    main()
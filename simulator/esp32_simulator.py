#!/usr/bin/env python3
"""
ESP32-S3 UART Simulator for V.O.I.D Link AI Development

This simulator emulates the ESP32-S3 UART interface, allowing development
and testing of the Linux AI application without physical hardware.
"""

import asyncio
import serial
import serial.tools.list_ports
import threading
import time
import random
import struct
import crcmod
import logging
import json
import sys
import os
from typing import Optional, Callable, List, Dict, Any
from dataclasses import dataclass
from enum import IntEnum
from collections import deque

# Add parent directory to path for imports
sys.path.insert(0, os.path.join(os.path.dirname(__file__), '..'))

# Configure logging
logging.basicConfig(
    level=logging.INFO,
    format='%(asctime)s [%(levelname)s] %(name)s: %(message)s'
)
logger = logging.getLogger('esp32_simulator')


# ============================================================================
# Protocol Constants (matching C++ implementation)
# ============================================================================

SYNC_BYTE_1 = 0xAA
SYNC_BYTE_2 = 0x55
SYNC_SIZE = 2
HEADER_SIZE = 4  # TYPE + SEQ + LENGTH (2 bytes)
CRC_SIZE = 2
MAX_PAYLOAD_SIZE = 2048
MAX_FRAME_SIZE = SYNC_SIZE + HEADER_SIZE + MAX_PAYLOAD_SIZE + CRC_SIZE

# CRC-16/CCITT-FALSE
CRC_POLYNOMIAL = 0x1021
CRC_INITIAL = 0xFFFF
crc16_func = crcmod.mkCrcFun(0x11021, initCrc=0xFFFF, rev=False, xorOut=0x0000)


class MessageType(IntEnum):
    MIC_PCM = 0x01
    SPK_PCM = 0x02
    PTT = 0x03
    MODE = 0x04
    STATUS = 0x05
    LORA_RX = 0x10
    LORA_TX_REQ = 0x11
    LORA_TX_RESULT = 0x12


class StatusCode(IntEnum):
    PING = 0x01
    PONG = 0x02
    READY = 0x03
    SHUTDOWN_REQ = 0x04
    SHUTDOWN_DONE = 0x05
    ERROR = 0x06


class PttState(IntEnum):
    RELEASED = 0x00
    PRESSED = 0x01


class OperatingMode(IntEnum):
    WALKIE_TALKIE = 0x00
    AI_MODE = 0x01


class LoraTxResult(IntEnum):
    SUCCESS = 0x00
    TIMEOUT = 0x01
    NACK = 0x02
    ERROR = 0xFF


@dataclass
class Frame:
    type: MessageType
    sequence: int
    payload: bytes
    crc: int
    valid: bool = True

    def to_bytes(self) -> bytes:
        """Serialize frame to bytes"""
        payload_len = len(self.payload)
        if payload_len > MAX_PAYLOAD_SIZE:
            raise ValueError(f"Payload too large: {payload_len}")

        frame = bytearray()
        frame.append(SYNC_BYTE_1)
        frame.append(SYNC_BYTE_2)
        frame.append(self.type)
        frame.append(self.sequence)
        frame.append(payload_len & 0xFF)
        frame.append((payload_len >> 8) & 0xFF)
        frame.extend(self.payload)

        # CRC over TYPE + SEQ + LENGTH + PAYLOAD
        crc_data = frame[SYNC_SIZE:]
        crc = crc16_func(crc_data)
        frame.append((crc >> 8) & 0xFF)  # Big-endian high byte
        frame.append(crc & 0xFF)         # Big-endian low byte

        return bytes(frame)

    @classmethod
    def from_bytes(cls, data: bytes) -> Optional['Frame']:
        """Parse frame from bytes"""
        if len(data) < SYNC_SIZE + HEADER_SIZE + CRC_SIZE:
            return None

        if data[0] != SYNC_BYTE_1 or data[1] != SYNC_BYTE_2:
            return None

        msg_type = MessageType(data[2])
        sequence = data[3]
        payload_len = data[4] | (data[5] << 8)

        if payload_len > MAX_PAYLOAD_SIZE:
            return None

        expected_len = SYNC_SIZE + HEADER_SIZE + payload_len + CRC_SIZE
        if len(data) < expected_len:
            return None

        payload = data[SYNC_SIZE + HEADER_SIZE:SYNC_SIZE + HEADER_SIZE + payload_len]
        crc = (data[-2] << 8) | data[-1]

        # Verify CRC
        crc_data = data[SYNC_SIZE:-CRC_SIZE]
        expected_crc = crc16_func(crc_data)
        valid = (crc == expected_crc)

        return cls(msg_type, sequence, payload, crc, valid)


class FrameParser:
    """Streaming frame parser for UART data"""

    def __init__(self, max_payload_size: int = MAX_PAYLOAD_SIZE):
        self.max_payload_size = max_payload_size
        self.buffer = bytearray()
        self.state = 'SYNC_1'

    def feed(self, data: bytes) -> List[Frame]:
        frames = []
        self.buffer.extend(data)

        while len(self.buffer) >= SYNC_SIZE:
            if self.state == 'SYNC_1':
                # Find first sync byte
                idx = self.buffer.find(SYNC_BYTE_1)
                if idx == -1:
                    self.buffer.clear()
                    break
                if idx > 0:
                    self.buffer = self.buffer[idx:]
                self.state = 'SYNC_2'

            elif self.state == 'SYNC_2':
                if len(self.buffer) < 2:
                    break
                if self.buffer[1] == SYNC_BYTE_2:
                    self.state = 'HEADER'
                else:
                    # Not a valid sync, shift by 1 and retry
                    self.buffer = self.buffer[1:]
                    self.state = 'SYNC_1'
                    continue

            elif self.state == 'HEADER':
                if len(self.buffer) < SYNC_SIZE + HEADER_SIZE:
                    break
                payload_len = self.buffer[4] | (self.buffer[5] << 8)
                if payload_len > self.max_payload_size:
                    # Invalid length, resync
                    self.buffer = self.buffer[1:]
                    self.state = 'SYNC_1'
                    continue
                self.expected_payload_len = payload_len
                self.state = 'PAYLOAD' if payload_len > 0 else 'CRC'

            elif self.state == 'PAYLOAD':
                needed = SYNC_SIZE + HEADER_SIZE + self.expected_payload_len
                if len(self.buffer) < needed:
                    break
                self.state = 'CRC'

            elif self.state == 'CRC':
                needed = SYNC_SIZE + HEADER_SIZE + self.expected_payload_len + CRC_SIZE
                if len(self.buffer) < needed:
                    break

                # Extract frame
                frame_data = bytes(self.buffer[:needed])
                frame = Frame.from_bytes(frame_data)
                if frame:
                    frames.append(frame)
                else:
                    logger.warning("Invalid frame received")

                # Remove processed data
                self.buffer = self.buffer[needed:]
                self.state = 'SYNC_1'

        return frames


# ============================================================================
# ESP32 Simulator
# ============================================================================

class ESP32Simulator:
    """
    Simulates ESP32-S3 UART interface for V.O.I.D Link AI development.
    """

    def __init__(self, port: str = '/tmp/void_link_sim', baudrate: int = 921600):
        self.port = port
        self.baudrate = baudrate
        self.serial: Optional[serial.Serial] = None
        self.parser = FrameParser()
        self.running = False
        self.sequence = 0

        # Callbacks
        self.on_frame_received: Optional[Callable[[Frame], None]] = None
        self.on_status_change: Optional[Callable[[bool, str], None]] = None

        # Simulated state
        self.ai_ready = False
        self.current_mode = OperatingMode.WALKIE_TALKIE
        self.ptt_pressed = False
        self.last_ping_time = 0
        self.missed_pongs = 0

        # Audio simulation
        self.audio_sample_rate = 16000
        self.audio_frame_size = 512  # bytes = 256 samples at 16-bit
        self.silence_frame = bytes(self.audio_frame_size)

        # LoRa simulation
        self.lora_messages = deque()
        self.lora_ack_pending = False

        # Virtual serial port (for socat/pty)
        self.master_fd = None
        self.slave_name = None

    def start(self, virtual_port: bool = False) -> bool:
        """Start the simulator"""
        if self.running:
            return True

        try:
            if virtual_port:
                # Create PTY pair for virtual serial
                import pty
                self.master_fd, slave_fd = pty.openpty()
                self.slave_name = os.ttyname(slave_fd)
                os.close(slave_fd)
                logger.info(f"Created virtual serial port: {self.slave_name}")
                self.serial = serial.Serial(self.slave_name, self.baudrate, timeout=0.1)
            else:
                # Use TCP socket or named pipe
                # For simplicity, we'll use a loopback approach
                self.serial = serial.Serial(self.port, self.baudrate, timeout=0.1)

            self.running = True
            self.read_thread = threading.Thread(target=self._read_loop, daemon=True)
            self.read_thread.start()

            self.process_thread = threading.Thread(target=self._process_loop, daemon=True)
            self.process_thread.start()

            if self.on_status_change:
                self.on_status_change(True, f"Simulator started on {self.port}")

            logger.info("ESP32 Simulator started")
            return True

        except Exception as e:
            logger.error(f"Failed to start simulator: {e}")
            return False

    def stop(self):
        """Stop the simulator"""
        self.running = False
        if self.serial and self.serial.is_open:
            self.serial.close()
        if self.master_fd is not None:
            os.close(self.master_fd)
        if self.on_status_change:
            self.on_status_change(False, "Simulator stopped")
        logger.info("ESP32 Simulator stopped")

    def _read_loop(self):
        """Read data from serial port"""
        while self.running and self.serial and self.serial.is_open:
            try:
                data = self.serial.read(1024)
                if data:
                    frames = self.parser.feed(data)
                    for frame in frames:
                        if frame.valid:
                            self._handle_frame(frame)
                        else:
                            logger.warning("CRC error in received frame")
            except Exception as e:
                if self.running:
                    logger.error(f"Read error: {e}")
            time.sleep(0.001)

    def _process_loop(self):
        """Main processing loop - simulates ESP32 behavior"""
        while self.running:
            now = time.time()

            # Send PING every 2 seconds when AI is ready
            if self.ai_ready and now - self.last_ping_time >= 2.0:
                self._send_ping()
                self.last_ping_time = now
                self.missed_pongs += 1
                if self.missed_pongs >= 3:
                    logger.warning("3 missed PONGs - simulating RK3576 unresponsive")
                    self._simulate_shutdown()

            # Send microphone frames when PTT pressed
            if self.ptt_pressed and self.ai_ready:
                self._send_mic_frame()

            # Process LoRa TX requests
            if self.lora_ack_pending:
                # Simulate LoRa transmission delay
                time.sleep(0.1)
                self._send_lora_tx_result(LoraTxResult.SUCCESS)
                self.lora_ack_pending = False

            time.sleep(0.01)

    def _handle_frame(self, frame: Frame):
        """Handle received frame from AI application"""
        if frame.type == MessageType.STATUS:
            if frame.payload and len(frame.payload) >= 1:
                status = StatusCode(frame.payload[0])
                if status == StatusCode.PONG:
                    self.missed_pongs = 0
                elif status == StatusCode.READY:
                    self.ai_ready = True
                    logger.info("AI application READY")
                elif status == StatusCode.SHUTDOWN_DONE:
                    logger.info("AI application SHUTDOWN_DONE")
                    self.ai_ready = False

        elif frame.type == MessageType.SPK_PCM:
            # Audio playback frame received
            pass

        elif frame.type == MessageType.LORA_TX_REQ:
            # AI wants to send LoRa message
            logger.info(f"LoRa TX request: {frame.payload[:50]}...")
            self.lora_ack_pending = True

        if self.on_frame_received:
            self.on_frame_received(frame)

    def _send_frame(self, frame: Frame):
        """Send frame to AI application"""
        if self.serial and self.serial.is_open:
            try:
                self.serial.write(frame.to_bytes())
                self.serial.flush()
            except Exception as e:
                logger.error(f"Write error: {e}")

    def _send_ping(self):
        frame = Frame(
            type=MessageType.STATUS,
            sequence=self._next_seq(),
            payload=bytes([StatusCode.PING]),
            crc=0
        )
        self._send_frame(frame)

    def _send_mic_frame(self):
        # Simulate microphone audio (silence or test tone)
        frame = Frame(
            type=MessageType.MIC_PCM,
            sequence=self._next_seq(),
            payload=self.silence_frame,
            crc=0
        )
        self._send_frame(frame)

    def _send_lora_tx_result(self, result: LoraTxResult):
        frame = Frame(
            type=MessageType.LORA_TX_RESULT,
            sequence=self._next_seq(),
            payload=bytes([result]),
            crc=0
        )
        self._send_frame(frame)

    def _next_seq(self) -> int:
        self.sequence = (self.sequence + 1) & 0xFF
        return self.sequence

    def _simulate_shutdown(self):
        """Simulate ESP32 forcing shutdown after missed heartbeats"""
        logger.warning("Simulating forced shutdown")
        self.ai_ready = False
        frame = Frame(
            type=MessageType.STATUS,
            sequence=self._next_seq(),
            payload=bytes([StatusCode.SHUTDOWN_REQ]),
            crc=0
        )
        self._send_frame(frame)

    # Public API for test scripts
    def press_ptt(self):
        """Simulate PTT press"""
        self.ptt_pressed = True
        frame = Frame(
            type=MessageType.PTT,
            sequence=self._next_seq(),
            payload=bytes([PttState.PRESSED]),
            crc=0
        )
        self._send_frame(frame)
        logger.info("PTT PRESSED")

    def release_ptt(self):
        """Simulate PTT release"""
        self.ptt_pressed = False
        frame = Frame(
            type=MessageType.PTT,
            sequence=self._next_seq(),
            payload=bytes([PttState.RELEASED]),
            crc=0
        )
        self._send_frame(frame)
        logger.info("PTT RELEASED")

    def set_mode(self, mode: OperatingMode):
        """Change operating mode"""
        self.current_mode = mode
        frame = Frame(
            type=MessageType.MODE,
            sequence=self._next_seq(),
            payload=bytes([mode]),
            crc=0
        )
        self._send_frame(frame)
        logger.info(f"Mode changed to: {mode.name}")

    def send_lora_message(self, text: str, emergency: bool = False):
        """Simulate receiving a LoRa message"""
        msg = {
            "id": f"msg_{int(time.time()*1000)}",
            "text": text,
            "emergency": emergency
        }
        payload = json.dumps(msg).encode()
        frame = Frame(
            type=MessageType.LORA_RX,
            sequence=self._next_seq(),
            payload=payload,
            crc=0
        )
        self._send_frame(frame)
        logger.info(f"Simulated LoRa RX: {text}")

    def inject_corruption(self, rate: float = 0.1):
        """Inject random corruption into outgoing frames"""
        # This would require modifying the frame sender
        pass

    def simulate_disconnect(self):
        """Simulate serial disconnect"""
        if self.serial and self.serial.is_open:
            self.serial.close()
        logger.info("Simulated disconnect")


# ============================================================================
# Test Scenarios
# ============================================================================

async def run_basic_test():
    """Basic communication test"""
    print("=" * 60)
    print("BASIC UART COMMUNICATION TEST")
    print("=" * 60)

    sim = ESP32Simulator(virtual_port=True)

    received_frames = []

    def on_frame(frame):
        received_frames.append(frame)
        print(f"RX: {frame.type.name} seq={frame.sequence} len={len(frame.payload)} valid={frame.valid}")

    def on_status(connected, msg):
        print(f"STATUS: {'CONNECTED' if connected else 'DISCONNECTED'} - {msg}")

    sim.on_frame_received = on_frame
    sim.on_status_change = on_status

    if not sim.start(virtual_port=True):
        print("Failed to start simulator")
        return False

    # Wait for connection
    await asyncio.sleep(1)

    # Simulate AI application sending READY
    # (In real test, the C++ app would do this)
    print("\n--- Simulating AI app READY ---")
    sim.ai_ready = True  # Simulate AI ready for test

    await asyncio.sleep(3)  # Wait for PING/PONG

    # Test PTT
    print("\n--- Testing PTT ---")
    sim.press_ptt()
    await asyncio.sleep(1)
    sim.release_ptt()
    await asyncio.sleep(1)

    # Test mode change
    print("\n--- Testing Mode Change ---")
    sim.set_mode(OperatingMode.AI_MODE)
    await asyncio.sleep(1)
    sim.set_mode(OperatingMode.WALKIE_TALKIE)
    await asyncio.sleep(1)

    # Test LoRa RX
    print("\n--- Testing LoRa RX ---")
    sim.send_lora_message("Hello from other device!")
    await asyncio.sleep(1)

    # Test emergency
    print("\n--- Testing Emergency ---")
    sim.send_lora_message("EMERGENCY: Need help!", emergency=True)
    await asyncio.sleep(1)

    sim.stop()

    print(f"\nTotal frames received: {len(received_frames)}")
    return True


async def run_protocol_test():
    """Test frame parsing and CRC"""
    print("=" * 60)
    print("PROTOCOL PARSING TEST")
    print("=" * 60)

    parser = FrameParser()

    # Test valid frame
    frame = Frame(
        type=MessageType.MIC_PCM,
        sequence=1,
        payload=b'test payload',
        crc=0
    )
    frame_bytes = frame.to_bytes()

    # Verify CRC
    test_frame = Frame.from_bytes(frame_bytes)
    assert test_frame is not None, "Failed to parse valid frame"
    assert test_frame.valid, "CRC validation failed"
    assert test_frame.type == MessageType.MIC_PCM
    assert test_frame.sequence == 1
    assert test_frame.payload == b'test payload'
    print("✓ Valid frame parsing")

    # Test CRC corruption
    corrupted = bytearray(frame_bytes)
    corrupted[-1] ^= 0xFF  # Flip last byte
    test_frame = Frame.from_bytes(bytes(corrupted))
    assert test_frame is not None
    assert not test_frame.valid, "Should detect CRC error"
    print("✓ CRC error detection")

    # Test streaming parse
    frames = parser.feed(frame_bytes[:10])
    assert len(frames) == 0, "Should not have complete frame yet"
    frames = parser.feed(frame_bytes[10:])
    assert len(frames) == 1, "Should have complete frame now"
    print("✓ Streaming parse")

    # Test resync after garbage
    garbage = b'\x00\x01\x02\x03\x04\x05'
    frames = parser.feed(garbage)
    frames = parser.feed(frame_bytes)
    assert len(frames) == 1, "Should resync after garbage"
    print("✓ Resync after garbage")

    print("All protocol tests passed!")
    return True


async def run_audio_test():
    """Test audio frame handling"""
    print("=" * 60)
    print("AUDIO FRAME TEST")
    print("=" * 60)

    sim = ESP32Simulator(virtual_port=True)

    mic_frames = 0

    def on_frame(frame):
        nonlocal mic_frames
        if frame.type == MessageType.MIC_PCM:
            mic_frames += 1

    sim.on_frame_received = on_frame

    if not sim.start(virtual_port=True):
        return False

    await asyncio.sleep(0.5)
    sim.ai_ready = True

    # Press PTT to start audio
    sim.press_ptt()
    await asyncio.sleep(2)  # Should send ~125 frames (16ms each)
    sim.release_ptt()

    print(f"MIC frames sent: {mic_frames}")
    print(f"Expected ~125 frames in 2 seconds at 16ms/frame")

    sim.stop()
    return True


async def main():
    """Run all tests"""
    print("V.O.I.D Link ESP32 Simulator Test Suite")
    print("=" * 60)

    # Run protocol tests first (no hardware needed)
    await run_protocol_test()

    # Try to run integration tests if pyserial supports PTY
    try:
        import pty
        has_pty = True
    except ImportError:
        has_pty = False
        print("\nPTY not available, skipping integration tests")

    if has_pty:
        await run_basic_test()
        await asyncio.sleep(1)
        await run_audio_test()

    print("\n" + "=" * 60)
    print("ALL TESTS COMPLETED")
    print("=" * 60)


if __name__ == '__main__':
    asyncio.run(main())
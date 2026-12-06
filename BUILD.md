# V.O.I.D Link AI — Build Instructions

## System Dependencies (Fedora)

Run as root:
```bash
sudo dnf install -y \
    cmake gcc-c++ python3-devel \
    alsa-lib-devel \
    vosk-devel \
    crcmod-python3
```

## Python Dependencies
```bash
pip3 install -r requirements.txt
pip3 install pyserial crcmod
```

## Build
```bash
mkdir -p build
cd build
cmake ..
make -j$(nproc)
```

## Run
```bash
# With default config
./void_link_ai

# With custom config
./void_link_ai -c /path/to/config.json
```

## Simulator
```bash
# Run simulator tests
cd simulator
python3 test_simulator.py

# Run interactive simulator
python3 esp32_simulator.py
```

## Project Structure
```
V.O.I.D-Link/
├── src/
│   ├── core/           # Application, configuration
│   ├── uart/           # UART protocol, frame parser, manager, heartbeat
│   ├── audio/          # PCM buffer, resampler, audio manager
│   ├── ai/
│   │   ├── stt/        # STT engine (Vosk implementation)
│   │   ├── tts/        # TTS engine (pyttsx3 implementation)
│   │   ├── llm/        # LLM engine (dummy for development)
│   │   └── vad/        # VAD engine (energy-based)
│   ├── emergency/      # Emergency knowledge base, retrieval, safety rules
│   ├── communication/  # LoRa message manager
│   └── power/          # Power management
├── simulator/          # ESP32-S3 UART simulator
├── tests/              # Unit and integration tests
├── external/           # Local dependencies (nlohmann_json, pybind11)
├── configs/            # Configuration files
└── models/             # Model storage (gitignored)
```

## Implemented Components

### ✅ UART Protocol
- Frame format: `0xAA 0x55 | TYPE | SEQ | LENGTH(LE) | PAYLOAD | CRC(BE)`
- CRC-16/CCITT-FALSE (polynomial 0x1021, init 0xFFFF, test vector "123456789" → 0x29B1)
- Message types: MIC_PCM, SPK_PCM, PTT, MODE, STATUS, LORA_RX, LORA_TX_REQ, LORA_TX_RESULT
- Status codes: PING, PONG, READY, SHUTDOWN_REQ, SHUTDOWN_DONE, ERROR
- Streaming frame parser with resync capability
- UART manager with async read/write threads
- Heartbeat manager (2s interval, 3 missed = forced shutdown)

### ✅ Audio Subsystem
- PCM circular buffer (configurable duration, default 60s = 1.92MB)
- Frame buffer (512 bytes = 256 samples at 16kHz 16-bit)
- Linear resampler (for future sample rate conversion)
- Audio manager with VAD integration
- Thread-safe producer/consumer pattern

### ✅ STT Engine (Vosk)
- Interface-based design for easy swapping
- Vosk implementation using `vosk-model-small-en-us-0.15`
- Streaming recognition with partial/final results
- Ready for sherpa-onnx integration

### ✅ TTS Engine (pyttsx3)
- Interface-based design
- pyttsx3 implementation with espeak-ng backend
- WAV file intermediate for audio data extraction
- Ready for sherpa-onnx Piper VITS integration

### ✅ LLM Engine
- Interface-based design
- Dummy implementation for development/testing
- Ready for RKLLM / llama.cpp integration

### ✅ VAD Engine
- Interface-based design
- Energy-based implementation (RMS threshold)
- Ready for Silero VAD integration

### ✅ Emergency Subsystem
- Knowledge base (JSON files organized by category)
- Retrieval engine (keyword-based search)
- Safety rules (mandatory disclaimers, dangerous pattern detection)
- Emergency manager coordinating all components
- Categories: bleeding, burns, fractures, physical_injuries, lost_navigation, dehydration, environmental_exposure

### ✅ Communication Manager
- Outgoing message queue with confirmation flow
- Incoming message history
- LoRa TX request/result handling
- Emergency message priority (no confirmation needed)

### ✅ Power Management
- State machine: STARTING → RUNNING → INACTIVE → SHUTTING_DOWN → SHUTDOWN_COMPLETE
- Inactivity timeout (configurable, default 5 min)
- Boot timeout (default 60s)
- Graceful shutdown sequence

### ✅ ESP32 Simulator
- Virtual PTY serial port
- Full protocol implementation (frame encoding/decoding, CRC)
- Simulated ESP32 behavior: PING/PONG, PTT, MODE, LoRa RX/TX
- Audio frame simulation
- Corruption injection, disconnect simulation
- Unit tests for protocol parsing

## Configuration
Edit `configs/void_link_config.json` (generated from template on first build).

Key settings:
- UART device, baud rate (921600)
- Audio sample rate (16000), frame size (512 bytes)
- STT/TTS/LLM engine selection and model paths
- Emergency knowledge base path
- Power timeouts

## Testing
```bash
# Simulator unit tests
cd simulator && python3 test_simulator.py

# Build and run C++ tests (after adding test targets)
cd build && make test
```

## Next Steps
1. Install system dependencies (requires sudo)
2. Build project
3. Test with simulator
4. Integrate sherpa-onnx for production STT/TTS
5. Integrate RKLLM for LLM on RK3576
6. Create emergency knowledge base JSON files
7. Hardware integration testing on ROCK 4D
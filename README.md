# V.O.I.D Link — Offline AI & Intelligent Communication System

<p align="center">
  <strong>Voice-Operated Intelligent Device Link</strong>
  <br/>
  An Offline, AI-Powered, LoRa-Based Intelligent Communication System
</p>

<p align="center">
  <img src="https://img.shields.io/badge/AI-Offline%20Edge%20AI-6D3EF6" />
  <img src="https://img.shields.io/badge/Compute-RK3576-blue" />
  <img src="https://img.shields.io/badge/Controller-ESP32--S3-orange" />
  <img src="https://img.shields.io/badge/Communication-LoRa-green" />
  <img src="https://img.shields.io/badge/Status-Development-yellow" />
  <img src="https://img.shields.io/badge/Language-C%2B%2B%20%7C%20Python-blue" />
</p>

---

## 1. Project Overview

**V.O.I.D Link** is an offline, AI-powered intelligent communication system designed to provide voice-based communication and local AI assistance without depending on internet connectivity, cloud services, or cellular networks.

The system consists of two independent handheld devices. Each device contains its own processing unit, audio interface, LoRa communication hardware, and offline AI capabilities.

Unlike conventional walkie-talkies, V.O.I.D Link combines long-range text-based wireless communication with local speech recognition, language understanding, speech synthesis, and emergency assistance.

The primary objective is to create a communication device that remains useful in environments where conventional communication infrastructure is unavailable or unreliable.

### Core Principles

- Completely offline AI inference
- Independent operation of both handheld devices
- LoRa-based communication
- Speech-to-text and text-to-speech processing
- Local language-model inference
- Intelligent message preparation and communication
- Offline emergency assistance
- Screenless hardware interaction
- Low-power standby through on-demand AI processing

---

## 2. Complete System Architecture

V.O.I.D Link uses a dual-processor architecture.

Each handheld device contains two primary processing units:

| Component | Primary Responsibility |
|-----------|------------------------|
| Radxa ROCK 4D (RK3576, 8GB) | Offline AI processing and Linux application |
| ESP32-S3 N8R8 | Real-time hardware control, audio interfaces, and LoRa communication |

The two processors communicate through a UART interface.

### High-Level Architecture

```mermaid
flowchart TB
    subgraph DEVICE_A["V.O.I.D Link — Device A"]
        MIC_A["INMP441 Microphone"]
        ESP_A["ESP32-S3"]
        RK_A["RK3576 / ROCK 4D"]
        AI_A["Offline AI Pipeline"]
        RADIO_A["SX1262 LoRa"]

        MIC_A --> ESP_A
        ESP_A <-->|UART / PCM| RK_A
        RK_A --> AI_A
        ESP_A <--> RADIO_A
    end

    subgraph DEVICE_B["V.O.I.D Link — Device B"]
        MIC_B["INMP441 Microphone"]
        ESP_B["ESP32-S3"]
        RK_B["RK3576 / ROCK 4D"]
        AI_B["Offline AI Pipeline"]
        RADIO_B["SX1262 LoRa"]
        AMP_B["MAX98357A"]
        SPK_B["Speaker"]

        MIC_B --> ESP_B
        ESP_B <-->|UART / PCM| RK_B
        RK_B --> AI_B
        ESP_B <--> RADIO_B
        RK_B --> ESP_B
        ESP_B --> AMP_B
        AMP_B --> SPK_B
    end

    RADIO_A <-->|LoRa Text / Protocol Data| RADIO_B
```

Both devices have equivalent hardware and software responsibilities. The diagram illustrates the communication path rather than a permanent master-slave arrangement.

### System Division

**RK3576 — AI Processing Unit** (Himanshu's Responsibility)

Responsible for:
- Offline speech recognition (STT)
- Local language-model inference (LLM)
- Offline speech synthesis (TTS)
- Intent recognition
- Intelligent message generation
- Emergency knowledge retrieval
- AI application logic
- Linux-based system management
- Linux-side UART communication service
- Fake-RK3576 simulator for ESP32 firmware testing
- AI model optimization and deployment on RK3576

**ESP32-S3 — Real-Time Controller** (Divyanshu's Responsibility)

Responsible for:
- Microphone audio capture (I2S)
- Speaker audio playback (I2S)
- LoRa communication (SX1262)
- Physical controls (PTT, mode switch, SOS button)
- Push-to-talk handling
- Mode selection
- Battery monitoring
- Power control of the RK3576 (5V converter enable)
- UART communication with the AI processor
- Direct SOS/ALERT transmission independent of RK3576

> **Note:** The ESP32-S3 does not run the conversational LLM or the primary STT/TTS pipeline. The AI subsystem communicates with the ESP32-S3 subsystem through the documented UART interface. Hardware and firmware implementation is Divyanshu's scope; this repository documents the AI/Linux software subsystem.

---

## 3. Operating Modes

V.O.I.D Link has two primary operating modes selected through a physical sliding switch.

### Mode 1 — Normal Walkie-Talkie Mode

This mode provides voice communication using text transmission over LoRa. The LLM is not required in this mode.

**Communication Workflow:**

```mermaid
flowchart TD
    A["User speaks"] --> B["INMP441 Microphone"]
    B --> C["ESP32-S3 audio capture (I2S)"]
    C --> D["PCM over UART"]
    D --> E["RK3576 STT"]
    E --> F["Recognized text"]
    F --> G["ESP32-S3"]
    G --> H["SX1262 LoRa transmission"]
    H --> I["Receiving ESP32-S3"]
    I --> J["Receiving RK3576"]
    J --> K["Offline TTS"]
    K --> L["PCM over UART"]
    L --> M["ESP32-S3 audio playback"]
    M --> N["MAX98357A → Speaker"]
```

**Key Characteristics:**
- Speech is converted into text before transmission
- LoRa carries text and protocol data, not continuous voice
- The receiving device converts received text into speech
- The process works in both directions
- The LLM is not loaded in this mode
- STT and TTS remain available through the local RK3576

### Mode 2 — Offline AI Mode

This mode activates the local AI assistant for conversational interaction and intelligent message preparation.

**Processing Workflow:**

```mermaid
flowchart TD
    A["User speaks"] --> B["ESP32-S3"]
    B --> C["UART PCM transfer"]
    C --> D["Offline STT"]
    D --> E["Recognized text"]
    E --> F["Intent Recognition"]
    F --> G{"Request Type"}
    G -->|General / Chat| H["Local LLM"]
    G -->|Emergency| I["Emergency Knowledge Base"]
    I --> H
    H --> J["Response Generation"]
    J --> K["Offline TTS"]
    K --> L["PCM over UART"]
    L --> M["ESP32-S3"]
    M --> N["MAX98357A"]
    N --> O["Speaker"]
```

The AI can:
- Understand natural-language requests
- Answer questions locally
- Interpret user intent
- Prepare messages for another device (with user confirmation)
- Provide emergency assistance
- Generate structured communication requests

### Intelligent Communication Example

**Person A says:**  
> "Tell Person B that we need to find shelter."

**The AI:**
1. Recognizes the speech (STT)
2. Understands the user's intent (Intent Recognition)
3. Generates a concise message (LLM)
4. Asks the user for confirmation (TTS → "Send: 'Need shelter. Current location unknown.' Confirm?")
5. Sends the approved message through the ESP32 and LoRa subsystem
6. The receiving device converts the message into speech (TTS)

This makes communication more intelligent than conventional text-based walkie-talkies.

---

## 4. Offline AI Architecture

The AI processing pipeline runs locally on the RK3576. No cloud-based inference is required.

### AI Pipeline

```mermaid
flowchart TB
    INPUT["Incoming PCM Audio (16 kHz)"]
    VAD["Voice Activity Detection<br/>(Silero VAD)"]
    STT["Speech-to-Text<br/>(sherpa-onnx Streaming Zipformer)"]
    INTENT["Intent Recognition<br/>(LLM-based classifier)"]
    ROUTER{"Request Type"}
    LLM["Local Language Model<br/>(Qwen2.5-1.5B-Instruct via RKLLM)"]
    KB["Emergency Knowledge Base<br/>(Local retrieval)"]
    RESPONSE["Response Generation"]
    TTS["Text-to-Speech<br/>(sherpa-onnx Piper VITS)"]
    OUTPUT["16 kHz PCM Audio → UART"]

    INPUT --> VAD
    VAD --> STT
    STT --> INTENT
    INTENT --> ROUTER
    ROUTER -->|General / Chat| LLM
    ROUTER -->|Emergency| KB
    KB --> LLM
    LLM --> RESPONSE
    RESPONSE --> TTS
    TTS --> OUTPUT
```

### 4.1 Speech-to-Text (STT)

**Target Framework:** sherpa-onnx  
**Initial Model Candidate:** `sherpa-onnx-streaming-zipformer-en-2023-06-21`

**Purpose:**
- Convert incoming speech into text
- Support offline recognition
- Process audio incrementally (streaming)
- Provide text for normal communication and AI processing

**Current Prototype Implementation (Laptop Development):**
- Framework: Vosk (`vosk-model-small-en-us-0.15`)
- Accuracy: ~80% WER (known limitation of small model)
- This prototype is for development and UART protocol testing only
- The production target on RK3576 is sherpa-onnx with the Zipformer model

**Future Language Support:** Hindi and other languages, subject to model availability and benchmarking on RK3576.

### 4.2 Text-to-Speech (TTS)

**Target Framework:** sherpa-onnx  
**Initial Model Candidate:** `vits-piper-en_US-lessac-medium`

**Purpose:**
- Convert received messages into speech
- Speak AI-generated responses
- Deliver emergency guidance through the speaker
- Operate without internet connectivity

**Current Prototype Implementation (Laptop Development):**
- Framework: pyttsx3 with espeak-ng backend
- This prototype is for development and audio pipeline testing only
- The production target on RK3576 is sherpa-onnx with Piper VITS

**Target Audio Output Format:**

| Parameter | Target |
|-----------|--------|
| Sample rate | 16 kHz |
| Channels | Mono |
| Sample format | Signed 16-bit PCM |
| Byte order | Little-endian |

TTS output will be resampled to the target format before transmission to the ESP32-S3.

### 4.3 Local Language Model (LLM)

**Initial Model Candidate:** Qwen2.5-1.5B-Instruct  
**Proposed Runtime:** RKLLM (Rockchip NPU acceleration toolkit)

The LLM provides the intelligence layer. Its responsibilities include:
- Natural-language understanding
- Intent classification
- Contextual response generation
- Intelligent message preparation
- Emergency request interpretation
- Structured output generation (JSON for LoRa transmission)

> **Validation Required:** The exact model conversion, quantization, runtime compatibility, NPU utilization, inference performance, and memory requirements on RK3576 must be validated on the actual hardware. RKLLM toolkit compatibility and quantization pipeline are untested at this stage.

### 4.4 Voice Activity Detection

**Initial Candidate:** Silero VAD (ONNX runtime)

**Purpose:**
- Identify speech activity
- Reduce unnecessary processing
- Help manage audio segmentation
- Support efficient speech capture

### Model and Framework Summary

| Component | Production Target | Current Prototype |
|-----------|-------------------|-------------------|
| STT | sherpa-onnx Streaming Zipformer (`sherpa-onnx-streaming-zipformer-en-2023-06-21`) | Vosk (`vosk-model-small-en-us-0.15`) |
| TTS | sherpa-onnx Piper VITS (`vits-piper-en_US-lessac-medium`) | pyttsx3 + espeak-ng |
| LLM | Qwen2.5-1.5B-Instruct | Not yet integrated |
| LLM Runtime | RKLLM (NPU) | — |
| VAD | Silero VAD (ONNX) | Not yet integrated |
| Main Application | C++ (CMake) | Python prototypes |
| Development Utilities | Python | Python |

> **These are initial implementation selections and candidates.** Their compatibility, quantization, inference performance, NPU utilization, and memory requirements on RK3576 remain subject to testing. The current Python prototypes (Vosk, pyttsx3) are for development environment validation only and will not run on the ESP32-S3 or RK3576 in their current form.

---

## 5. Emergency Assistance System

Emergency assistance is an integrated capability of Offline AI Mode, not a separate hardware mode.

The system is intended to provide useful assistance when users encounter emergencies or are operating in environments without conventional communication infrastructure.

### Emergency Processing Workflow

```mermaid
flowchart TD
    A["User describes emergency"] --> B["Offline STT"]
    B --> C["Emergency Intent Classification"]
    C --> D["Emergency Category"]
    D --> E["Local Knowledge Retrieval"]
    E --> F["Safety Rules and Validation"]
    F --> G["Short Guidance Generation"]
    G --> H["Offline TTS"]
    H --> I["Speaker Output"]
    D --> J["Structured ALERT Message"]
    J --> K["ESP32-S3 via UART"]
    K --> L["LoRa Transmission"]
```

### Initial Emergency Categories

- Bleeding
- Burns
- Fractures
- Physical injuries
- Getting lost / navigation
- Dehydration
- Environmental exposure (heat, cold, altitude)
- Other common survival emergencies

### Emergency Knowledge Base

The knowledge system will store verified information locally.

**Potential Source Categories:**
- Red Cross / Red Crescent first-aid guidance
- World Health Organization resources
- Relevant Indian government emergency guidance (NDMA, etc.)

**System Requirements:**
- Retrieve relevant information instead of relying entirely on LLM memory
- Use reviewed instructions for critical first-aid guidance
- Avoid fabricating medical procedures
- Clearly handle uncertainty (e.g., "I don't have specific guidance for this situation")
- Recommend professional emergency assistance where appropriate

> **Disclaimer:** The LLM is not a qualified medical professional. Critical emergency guidance must come from vetted local sources and reviewed rules. The system is an assistance tool, not a replacement for professional emergency services.

### Direct SOS Functionality (ESP32-S3 Independent)

The ESP32-S3 must be capable of transmitting an emergency alert without requiring the RK3576.

**Proposed Interaction:**
- A three-second PTT hold triggers SOS
- ESP32 generates the structured alert locally
- LoRa transmits it directly
- An `ALL_CLEAR` event supports alert cancellation or clearance

This preserves the basic emergency communication path even if the AI processor is unavailable, powered down, or unresponsive.

---

## 6. Inter-Processor Communication (UART)

The ESP32-S3 and RK3576 communicate through UART. The interface is designed to transfer audio, control messages, status information, and communication requests.

### UART Configuration

| Parameter | Configuration |
|-----------|---------------|
| Baud rate | 921600 |
| Format | 8N1 |
| ESP32 TX | GPIO 41 |
| ESP32 RX | GPIO 42 |
| RK3576 UART | UART4 (physical header pins 11/15) |
| Alive signal | ESP32 GPIO 40 (HIGH = RK3576 expected alive) |
| 5V enable | ESP32 GPIO 39 (controls RK3576 power converter) |

> **Physical pin mappings must be checked against the actual board revisions and device-tree configuration before wiring.**

### UART Frame Format

```text
+----------+------+-----+----------------+---------+----------+
| SYNC     | TYPE | SEQ | LENGTH         | PAYLOAD | CRC      |
+----------+------+-----+----------------+---------+----------+
| AA 55    | 1 B  | 1 B | 2 B Little End. | Variable| 2 B BE   |
+----------+------+-----+----------------+---------+----------+
```

- **Sync:** 2 bytes (`0xAA 0x55`)
- **Type:** 1 byte (message type)
- **Sequence:** 1 byte (increments per frame, wraps at 255)
- **Length:** 2 bytes, little-endian (payload length only, max 2048)
- **Payload:** Variable (0–2048 bytes)
- **CRC:** 2 bytes, big-endian (CRC-16/CCITT-FALSE over TYPE + SEQ + LENGTH + PAYLOAD)

### CRC Configuration

- Algorithm: CRC-16/CCITT-FALSE
- Polynomial: `0x1021`
- Initial value: `0xFFFF`
- CRC byte order: Big-endian
- Validation test: `"123456789"` produces `0x29B1`

**Maximum accepted payload length:** 2048 bytes.

The parser must validate frame length and CRC and recover from corrupted or incomplete frames by rescanning for the synchronization sequence.

### Message Types

| Type (Hex) | Name | Direction | Description |
|------------|------|-----------|-------------|
| `0x01` | MIC_PCM | ESP32 → RK3576 | Microphone audio frames (512 bytes = 16 ms @ 16 kHz) |
| `0x02` | SPK_PCM | RK3576 → ESP32 | Speaker audio frames (512 bytes = 16 ms @ 16 kHz) |
| `0x03` | PTT | ESP32 → RK3576 | Push-to-talk state change (pressed/released) |
| `0x04` | MODE | ESP32 → RK3576 | Operating mode change (Walkie-Talkie / AI) |
| `0x05` | STATUS | Both | Status/heartbeat (see Status Codes table) |
| `0x10` | LORA_RX | ESP32 → RK3576 | Received LoRa packet delivered to AI |
| `0x11` | LORA_TX_REQ | RK3576 → ESP32 | Request to transmit LoRa packet |
| `0x12` | LORA_TX_RESULT | ESP32 → RK3576 | Transmission result (ACK/NACK/timeout) |

### Status Codes (Payload of TYPE `0x05`)

| Code | Name | Direction | Description |
|------|------|-----------|-------------|
| `0x01` | PING | ESP32 → RK3576 | Heartbeat ping (every 2 s during active session) |
| `0x02` | PONG | RK3576 → ESP32 | Heartbeat response |
| `0x03` | READY | RK3576 → ESP32 | AI application fully initialized and ready |
| `0x04` | SHUTDOWN_REQ | ESP32 → RK3576 | Request clean shutdown |
| `0x05` | SHUTDOWN_DONE | RK3576 → ESP32 | Clean shutdown complete, filesystems unmounted |
| `0x06` | ERROR | Both | Error notification (payload: error code + message) |

**Heartbeat Behavior:**
- ESP32 sends PING every 2 seconds during an active session
- RK3576 must respond with PONG within 500 ms
- Three consecutive missed PONG responses indicate an unresponsive RK3576
- On three missed PONGs, ESP32 initiates forced shutdown sequence

---

## 7. Audio Processing and Buffering

The ESP32-S3 owns the microphone and speaker interfaces (I2S). The RK3576 performs the primary speech processing.

### Audio Specifications

| Parameter | Specification |
|-----------|---------------|
| Sample rate | 16,000 Hz |
| Channels | Mono |
| Bit depth | 16-bit |
| Encoding | Signed PCM |
| Byte order | Little-endian |
| Frame size | 512 bytes (256 samples) |
| Frame duration | 16 ms |

### Buffering

A 60-second circular audio buffer is the initial design target.

**Required capacity:**
```
16,000 samples/s × 2 bytes/sample × 60 s = 1,920,000 bytes (~1.83 MB)
```

The main buffer is intended for ESP32-S3 PSRAM, with suitable DMA-capable internal RAM buffers for audio peripherals.

**Buffer sizes and actual memory allocation must be validated against the ESP32-S3 firmware and hardware configuration.**

---

## 8. Power-Aware AI Execution

The RK3576 is not intended to remain powered continuously. The ESP32-S3 remains active during standby and maintains hardware control and LoRa availability.

### Startup Sequence

1. User requests AI processing (presses PTT in AI mode, or mode switch)
2. ESP32 enables the switched 5V converter (GPIO 39 HIGH)
3. RK3576 powers on
4. Linux boots
5. The AI application starts (systemd service or init script)
6. RK3576 reports `READY` (STATUS `0x03`) over UART
7. Audio and AI processing begin

**Boot Timeout:** If `READY` is not received within 60 seconds, ESP32 cuts power and reports failure.

### Shutdown Sequence

1. ESP32 sends `SHUTDOWN_REQ` (STATUS `0x04`)
2. Linux stops active processing (STT, LLM, TTS)
3. Filesystems are cleanly unmounted (sync + unmount)
4. RK3576 reports `SHUTDOWN_DONE` (STATUS `0x05`)
5. Alive signal (GPIO 40) goes LOW
6. ESP32 waits for the agreed grace period (default: 2 s)
7. ESP32 disables the 5V converter (GPIO 39 LOW)

**Proposed Inactivity Timeout:** Approximately 3–5 minutes of no PTT activity in AI mode, subject to testing.

### Recovery Behaviour

The system should handle:
- Failed startup (no READY within timeout → power cycle retry, then error)
- Missing READY signal
- Missed heartbeat responses (3× PONG miss → forced shutdown)
- Application crashes (watchdog → ERROR status → restart)
- Failed shutdown (timeout → force power cut)
- Unexpected RK3576 disconnection (alive signal LOW without SHUTDOWN_DONE)

**LoRa communication and direct SOS must remain available when the AI processor fails.**

---

## 9. Linux Software Architecture

The RK3576 runs the main AI application. The proposed implementation uses C++ for the core application and Python for development, testing, and simulation utilities.

### Software Components

| Module | Responsibility |
|--------|----------------|
| `main` | Application lifecycle, coordination, signal handling |
| `audio` | PCM processing, resampling, buffering, format conversion |
| `stt` | Speech recognition integration (sherpa-onnx) |
| `tts` | Speech synthesis integration (sherpa-onnx) |
| `llm` | Local model inference (RKLLM runtime) |
| `intent` | Intent classification and request routing |
| `emergency` | Emergency processing, safety logic, classification |
| `knowledge_base` | Local information retrieval, indexing, search |
| `uart` | ESP32 communication, framing, CRC, protocol state machine |
| `communication` | Message handling, LoRa TX/RX requests, confirmation flow |
| `power` | Startup/shutdown coordination, inactivity timer |
| `system` | Logging, status reporting, watchdog, recovery |

### Repository Structure

The AI subsystem is organized as follows:

```text
V.O.I.D-Link/
│
├── README.md
├── requirements.txt          # Python development dependencies
├── STT_TTS_GUIDE.txt         # Development notes and troubleshooting
│
├── ai/
│   ├── models/               # Model storage (gitignored, downloaded at build)
│   │   ├── stt/
│   │   ├── tts/
│   │   └── llm/
│   │
│   ├── src/
│   │   ├── main/             # C++ application entry point
│   │   ├── audio/            # PCM processing, buffering
│   │   ├── stt/              # STT integration
│   │   ├── tts/              # TTS integration
│   │   ├── llm/              # LLM integration (RKLLM)
│   │   ├── intent/           # Intent classification
│   │   ├── emergency/        # Emergency processing
│   │   ├── knowledge_base/   # Local retrieval system
│   │   ├── communication/    # Message handling, LoRa requests
│   │   ├── uart/             # UART protocol implementation
│   │   └── power/            # Power management
│   │
│   ├── simulator/
│   │   └── fake_rk3576/      # Python UART simulator for ESP32 testing
│   │
│   ├── tests/
│   │   ├── unit/
│   │   ├── integration/
│   │   ├── uart/
│   │   ├── audio/
│   │   └── emergency/
│   │
│   ├── knowledge_base/       # Emergency knowledge data files
│   ├── scripts/              # Build, download, conversion scripts
│   ├── config/               # Configuration files
│   ├── docs/                 # Additional documentation
│   └── CMakeLists.txt        # C++ build configuration
│
├── stt/                      # Current Python STT prototype (Vosk)
│   ├── stt.py
│   └── model/                # vosk-model-small-en-us-0.15
│
├── tts/                      # Current Python TTS prototype (pyttsx3)
│   └── tts.py
│
└── hardware/                 # Hardware documentation and shared interfaces
    └── [Pinouts, schematics, interface specs]
```

> **Note:** The `stt/` and `tts/` directories at the repository root contain the current Python prototypes for laptop development. The production C++ implementation will reside under `ai/src/`. The directory structure above represents the intended organization; directories will be created as implementation progresses.

---

## 10. Development and Testing Environment

Initial development takes place on Fedora Linux (laptop). This is a **development and testing environment only** — it is not the final AI server.

The laptop is used for:
- AI model experimentation and benchmarking
- STT and TTS development and accuracy testing
- C++ application development and debugging
- UART protocol implementation and testing
- Fake-RK3576 simulator development
- Automated testing and CI

**Final AI Deployment Target:** Radxa ROCK 4D with RK3576 (8GB RAM).

### Fake-RK3576 Simulator

A Python-based simulator will be developed to emulate the RK3576 UART interface. This allows the ESP32 firmware to be tested before the actual AI hardware is integrated.

**Simulator Capabilities:**
- UART frame reception and transmission
- CRC validation
- PCM frame loopback testing
- PING/PONG heartbeat simulation
- READY and shutdown event simulation
- Error response injection
- Communication protocol testing
- Configurable latency and failure injection

### Testing Priorities

| Test | Objective |
|------|-----------|
| STT accuracy | Measure speech recognition quality (WER) on target models |
| TTS quality | Evaluate speech intelligibility (MOS) |
| UART reliability | Validate framing, CRC, error recovery |
| Audio latency | Measure end-to-end response time (mic → speaker) |
| LLM performance | Measure inference latency, memory, NPU utilization |
| Emergency tests | Verify safe, accurate responses to test scenarios |
| Boot time | Measure cold boot to READY |
| Shutdown time | Measure clean shutdown duration |
| Power consumption | Measure idle, STT, LLM, TTS power draw |
| Recovery | Test processor failure handling and restart |

> **No performance figures should be considered verified until measured on the target hardware (RK3576).**

---

## 11. Development Roadmap

### Phase 1 — Laptop AI Prototype (Current)

- [x] Set up Fedora development environment
- [x] Install and verify Vosk STT prototype
- [x] Install and verify pyttsx3 TTS prototype (espeak-ng backend)
- [ ] Build sherpa-onnx from source
- [ ] Integrate sherpa-onnx Streaming Zipformer STT
- [ ] Integrate sherpa-onnx Piper VITS TTS
- [ ] Build basic PCM processing pipeline (resampling, buffering)
- [ ] Test offline speech recognition and synthesis quality

**Milestone:** A complete offline speech input and spoken response pipeline using production-target frameworks.

### Phase 2 — Audio and UART Integration

- [ ] Implement UART framing, CRC, and protocol state machine (C++)
- [ ] Build the fake-RK3576 simulator (Python)
- [ ] Integrate PCM transfer over UART (simulator ↔ ESP32)
- [ ] Test ESP32-to-RK3576 communication with simulator
- [ ] Validate audio buffering and flow control
- [ ] Implement STATUS/PING/PONG/READY/SHUTDOWN handshake

**Milestone:** ESP32 and AI software communicate reliably over UART (simulated).

### Phase 3 — Local LLM Integration

- [ ] Prepare Qwen2.5-1.5B-Instruct model files
- [ ] Evaluate RKLLM toolkit compatibility and conversion pipeline
- [ ] Convert and quantize model for RK3576 NPU
- [ ] Deploy and benchmark on RK3576 hardware
- [ ] Implement intent recognition (LLM-based classifier)
- [ ] Implement response generation

**Milestone:** Offline conversational AI running on the target hardware (RK3576).

### Phase 4 — Intelligent Communication

- [ ] Implement message preparation from user intent
- [ ] Implement user confirmation flow (TTS prompt → PTT confirm)
- [ ] Integrate LoRa TX request / result protocol
- [ ] Handle message delivery results and retries
- [ ] Test two-device communication (simulated + hardware)

**Milestone:** AI-assisted communication between two devices.

### Phase 5 — Emergency Intelligence

- [ ] Build the emergency knowledge base (curated, verified sources)
- [ ] Implement retrieval system (keyword + semantic search)
- [ ] Implement emergency classification (LLM + rule-based)
- [ ] Add safety rules and validation layer
- [ ] Create and validate emergency test scenarios
- [ ] Integrate structured ALERT message format

**Milestone:** Local emergency assistance and emergency communication.

### Phase 6 — Final Integration and Optimization

- [ ] Integrate all components into single C++ application
- [ ] Test on both handheld devices (full hardware)
- [ ] Optimize model execution (quantization, batching, NPU)
- [ ] Measure and optimize latency and power
- [ ] Validate startup and shutdown sequences
- [ ] Test recovery and extended offline operation
- [ ] Field testing in realistic environments

**Milestone:** Two independently operating V.O.I.D Link devices.

---

## 12. Responsibilities and Project Boundaries

This repository documents the **AI/ML and Linux software subsystem** led by **Himanshu**.

### Himanshu — AI/ML and Linux Software

**Responsibilities:**
- Offline STT integration (sherpa-onnx Zipformer)
- Offline TTS integration (sherpa-onnx Piper VITS)
- Local LLM integration (Qwen2.5-1.5B-Instruct via RKLLM)
- AI intent recognition and request routing
- Emergency knowledge system (retrieval, safety rules)
- AI application development (C++ main application)
- Linux-side UART communication service
- Fake-RK3576 simulator (Python)
- AI model optimization, quantization, deployment
- RK3576 deployment and benchmarking
- Integration testing of the AI subsystem

### Divyanshu — ESP32-S3 Firmware and LoRa Subsystem

The broader architecture depends on a separate embedded subsystem responsible for:
- ESP32-S3 firmware (FreeRTOS / ESP-IDF)
- SX1262 LoRa integration and radio configuration
- Radio packet protocol (fragmentation, reassembly, acknowledgements)
- Physical hardware controls (PTT, mode switch, SOS button, LEDs)
- Audio peripheral interfaces (I2S for INMP441 and MAX98357A)
- Direct SOS and ALERT transmission (independent of RK3576)
- Battery monitoring and power management
- ESP32-to-RK3576 hardware communication (UART, power control)

**The AI subsystem communicates with this subsystem through the documented UART interface.** Hardware and firmware implementation is Divyanshu's scope.

---

## 13. Current Development Status

**Project Status:** Architecture defined; initial Python prototypes operational; C++ implementation pending.

| Component | Status | Notes |
|-----------|--------|-------|
| Overall architecture | Defined | Documented in this README |
| Dual-processor architecture | Defined | Hardware selected, interfaces specified |
| STT model selection | Initial candidate | sherpa-onnx Zipformer (production); Vosk (prototype) |
| TTS model selection | Initial candidate | sherpa-onnx Piper VITS (production); pyttsx3 (prototype) |
| LLM selection | Initial candidate | Qwen2.5-1.5B-Instruct |
| LLM runtime | Proposed | RKLLM (untested on hardware) |
| VAD selection | Initial candidate | Silero VAD (ONNX) |
| UART interface | Working specification | Frame format, CRC, message types defined |
| AI application (C++) | Pending implementation | Architecture designed |
| STT integration (sherpa-onnx) | Pending implementation | Prototype works with Vosk |
| TTS integration (sherpa-onnx) | Pending implementation | Prototype works with pyttsx3 |
| LLM integration | Pending implementation | Model conversion untested |
| Emergency knowledge system | Pending implementation | Sources identified |
| Fake-RK3576 simulator | Pending implementation | Design specified |
| RK3576 deployment | Pending hardware validation | Requires ROCK 4D board |
| Complete two-device integration | Pending | Requires both subsystems |

> **The architecture is not the same as a completed implementation.** Model compatibility, quantization, inference performance, NPU utilization, memory requirements, power consumption, and hardware integration must be validated during development.

---

## 14. Design Philosophy

V.O.I.D Link is being developed around one central principle:

> **Communication and essential emergency functionality should not depend on internet infrastructure.**

The AI should be local, the communication should be independent of cellular networks, and each handheld device should be capable of operating independently.

The goal is not simply to create another walkie-talkie or a portable chatbot.

The goal is to combine intelligent offline assistance with independent wireless communication in a single handheld system.

---

## 15. References and Development Resources

### Speech Recognition and Synthesis

- [sherpa-onnx](https://github.com/k2-fsa/sherpa-onnx) — OnnxRuntime-based speech recognition and synthesis
- [sherpa-onnx Documentation](https://k2-fsa.github.io/sherpa/onnx/) — API reference and model zoo
- [Piper TTS](https://github.com/OHF-Voice/piper1-gpl) — Fast, local neural TTS
- [Vosk](https://alphacephei.com/vosk/) — Current prototype STT (offline, lightweight)
- [Silero VAD](https://github.com/snakers4/silero-vad) — Voice activity detection

### Language Models and Edge AI

- [Qwen2.5](https://github.com/QwenLM/Qwen2.5) — Qwen2.5 model family
- [RKLLM Toolkit](https://github.com/airockchip/rknn-llm) — Rockchip LLM runtime for NPU
- [RKNN Toolkit](https://github.com/airockchip/rknn-toolkit2) — General NPU inference toolkit
- [Radxa Documentation](https://docs.radxa.com/) — ROCK 4D / RK3576 documentation
- [ONNX Runtime](https://onnxruntime.ai/) — Cross-platform inference engine

### Embedded Communication

- [ESP-IDF](https://github.com/espressif/esp-idf) — ESP32-S3 development framework
- [Semtech SX126x Resources](https://www.semtech.com/products/wireless-rf/lora-connect/sx1262) — LoRa transceiver documentation
- [CRC-16/CCITT-FALSE](https://crccalc.com/) — CRC algorithm reference

---

<p align="center">
  <strong>V.O.I.D Link</strong>
  <br/>
  <em>Intelligent Communication. Independent Operation. Offline by Design.</em>
</p>
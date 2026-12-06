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
</p>

---

## 1. Project Overview

**V.O.I.D Link** is an offline, AI-powered intelligent communication system designed to provide voice-based communication and local AI assistance without depending on internet connectivity, cloud services or cellular networks.

The system consists of two independent handheld devices. Each device contains its own processing unit, audio interface, LoRa communication hardware and offline AI capabilities.

Unlike conventional walkie-talkies, V.O.I.D Link combines long-range text-based wireless communication with local speech recognition, language understanding, speech synthesis and emergency assistance.

The primary objective is to create a communication device that remains useful in environments where conventional communication infrastructure is unavailable or unreliable.

### Core principles

- Completely offline AI inference.
- Independent operation of both handheld devices.
- LoRa-based communication.
- Speech-to-text and text-to-speech processing.
- Local language-model inference.
- Intelligent message preparation and communication.
- Offline emergency assistance.
- Screenless hardware interaction.
- Low-power standby through on-demand AI processing.

## 2. Complete System Architecture

V.O.I.D Link uses a dual-processor architecture.

Each handheld device contains two primary processing units:

| Component | Primary responsibility |
|---|---|
| Radxa ROCK 4D (RK3576, 8GB) | Offline AI processing and Linux application |
| ESP32-S3 N8R8 | Real-time hardware control, audio interfaces and LoRa communication |

The two processors communicate through a UART interface.

### High-level architecture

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

### System division

**RK3576 — AI Processing Unit**

Responsible for:
- Offline speech recognition.
- Local language-model inference.
- Offline speech synthesis.
- Intent recognition.
- Intelligent message generation.
- Emergency knowledge retrieval.
- AI application logic.
- Linux-based system management.

**ESP32-S3 — Real-Time Controller**

Responsible for:
- Microphone audio capture.
- Speaker audio playback.
- LoRa communication.
- Physical controls.
- Push-to-talk handling.
- Mode selection.
- Battery monitoring.
- Power control of the RK3576.
- UART communication with the AI processor.

The ESP32-S3 does not run the conversational LLM or the primary STT/TTS pipeline.

---

## 3. Operating Modes

V.O.I.D Link has two primary operating modes selected through a physical sliding switch.

### Mode 1 — Normal Walkie-Talkie Mode

This mode provides voice communication using text transmission over LoRa.

**Communication workflow:**

```mermaid
flowchart TD
    A["User speaks"] --> B["INMP441"]
    B --> C["ESP32-S3 audio capture"]
    C --> D["PCM over UART"]
    D --> E["RK3576 STT"]
    E --> F["Recognized text"]
    F --> G["ESP32-S3"]
    G --> H["SX1262 LoRa"]
    H --> I["Receiving ESP32-S3"]
    I --> J["Receiving RK3576"]
    J --> K["Offline TTS"]
    K --> L["ESP32-S3 audio playback"]
    L --> M["Speaker"]
```

Key characteristics:

- Speech is converted into text before transmission.
- LoRa carries text and protocol data, not continuous voice.
- The receiving device converts received text into speech.
- The process works in both directions.
- The LLM is not loaded in this mode.
- STT and TTS remain available through the local RK3576.

### Mode 2 — Offline AI Mode

This mode activates the local AI assistant.

**Processing workflow:**

```mermaid
flowchart TD
    A["User speaks"] --> B["ESP32-S3"]
    B --> C["UART PCM transfer"]
    C --> D["Offline STT"]
    D --> E["Recognized text"]
    E --> F["Local LLM"]
    F --> G["Response generation"]
    G --> H["Offline TTS"]
    H --> I["PCM over UART"]
    I --> J["ESP32-S3"]
    J --> K["MAX98357A"]
    K --> L["Speaker"]
```

The AI can:
- Understand natural-language requests.
- Answer questions locally.
- Interpret user intent.
- Prepare messages for another device.
- Provide emergency assistance.
- Generate structured communication requests.

### Intelligent Communication Example

Person A says:

"Tell Person B that we need to find shelter."

The AI:

1. Recognizes the speech.
2. Understands the user's intent.
3. Generates a concise message.
4. Asks the user for confirmation.
5. Sends the approved message through the ESP32 and LoRa subsystem.
6. The receiving device converts the message into speech.

This makes communication more intelligent than conventional text-based walkie-talkies.

---

## 4. Offline AI Architecture

The AI processing pipeline runs locally on the RK3576.

No cloud-based inference is required.

### AI Pipeline

```mermaid
flowchart TB
    INPUT["Incoming PCM Audio"]
    VAD["Voice Activity Detection"]
    STT["Speech-to-Text"]
    INTENT["Intent Recognition"]
    ROUTER{"Request Type"}
    LLM["Local Language Model"]
    KB["Emergency Knowledge Base"]
    RESPONSE["Response Generation"]
    TTS["Text-to-Speech"]
    OUTPUT["16 kHz PCM Audio"]

    INPUT --> VAD
    VAD --> STT
    STT --> INTENT
    INTENT --> ROUTER
    ROUTER -->|General request| LLM
    ROUTER -->|Emergency| KB
    KB --> LLM
    LLM --> RESPONSE
    RESPONSE --> TTS
    TTS --> OUTPUT
```

### 4.1 Speech-to-Text (STT)

**Framework:** sherpa-onnx

**Initial model candidate:**

`sherpa-onnx-streaming-zipformer-en-2023-06-21`

Purpose:
- Convert incoming speech into text.
- Support offline recognition.
- Process audio incrementally.
- Provide text for normal communication and AI processing.

Initial implementation targets English speech.

Future language support may include Hindi and other languages, subject to model availability and benchmarking.

### 4.2 Text-to-Speech (TTS)

**Framework:** sherpa-onnx

**Initial model candidate:**

`vits-piper-en_US-lessac-medium`

Purpose:
- Convert received messages into speech.
- Speak AI-generated responses.
- Deliver emergency guidance through the speaker.
- Operate without internet connectivity.

The initial audio output target is:

| Parameter | Target |
|---|---|
| Sample rate | 16 kHz |
| Channels | Mono |
| Sample format | Signed 16-bit PCM |
| Byte order | Little-endian |

TTS output will be resampled to the target format before transmission to the ESP32-S3.

### 4.3 Local Language Model (LLM)

**Initial model candidate:** Qwen2.5-1.5B-Instruct

**Proposed runtime:** RKLLM

The LLM provides the intelligence layer.

Its responsibilities include:

- Natural-language understanding.
- Intent classification.
- Contextual response generation.
- Intelligent message preparation.
- Emergency request interpretation.
- Structured output generation.

The model is intended to run locally on the RK3576.

The exact model conversion, quantization, runtime compatibility and inference performance must be validated on the actual hardware.

### 4.4 Voice Activity Detection

**Initial candidate:** Silero VAD.

Purpose:
- Identify speech activity.
- Reduce unnecessary processing.
- Help manage audio segmentation.
- Support efficient speech capture.

### Model and Framework Summary

| Component | Initial selection |
|---|---|
| STT | sherpa-onnx Streaming Zipformer |
| TTS | sherpa-onnx Piper VITS |
| LLM | Qwen2.5-1.5B-Instruct |
| LLM runtime | RKLLM |
| VAD | Silero VAD |
| Main application | C++ |
| Development utilities | Python |

These are initial implementation selections and candidates. Their compatibility and performance on RK3576 remain subject to testing.

---

## 5. Emergency Assistance System

Emergency assistance is an integrated capability of Offline AI Mode, not a separate hardware mode.

The system is intended to provide useful assistance when users encounter emergencies or are operating in environments without conventional communication infrastructure.

### Emergency processing workflow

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
    D --> J["Structured ALERT"]
    J --> K["ESP32-S3"]
    K --> L["LoRa Transmission"]
```

### Initial emergency categories

- Bleeding.
- Burns.
- Fractures.
- Physical injuries.
- Getting lost.
- Dehydration.
- Environmental exposure.
- Other common survival emergencies.

### Emergency Knowledge Base

The knowledge system will store verified information locally.

Potential source categories:
- Red Cross / Red Crescent guidance.
- World Health Organization resources.
- Relevant Indian government emergency guidance.

The system must:
- Retrieve relevant information instead of relying entirely on LLM memory.
- Use reviewed instructions for critical first-aid guidance.
- Avoid fabricating medical procedures.
- Clearly handle uncertainty.
- Recommend professional emergency assistance where appropriate.

### Direct SOS Functionality

The ESP32-S3 must be capable of transmitting an emergency alert without requiring the RK3576.

Proposed interaction:

- A three-second PTT hold triggers SOS.
- ESP32 generates the structured alert.
- LoRa transmits it directly.
- An `ALL_CLEAR` event supports alert cancellation or clearance.

This preserves the basic emergency communication path even if the AI processor is unavailable.

---

## 6. Inter-Processor Communication

The ESP32-S3 and RK3576 communicate through UART.

The interface is designed to transfer audio, control messages, status information and communication requests.

### UART Configuration

| Parameter | Configuration |
|---|---|
| Baud rate | 921600 |
| Format | 8N1 |
| ESP32 TX | GPIO 41 |
| ESP32 RX | GPIO 42 |
| RK3576 UART | UART4, header pins 11/15 |
| Alive signal | ESP32 GPIO 40 |
| 5V enable | ESP32 GPIO 39 |

Physical pin mappings must be checked against the actual board revisions and device-tree configuration before wiring.

### UART Frame Format

```text
+----------+------+-----+----------------+---------+----------+
| SYNC     | TYPE | SEQ | LENGTH         | PAYLOAD | CRC      |
+----------+------+-----+----------------+---------+----------+
| AA 55    | 1 B  | 1 B | 2 B Little End. | Variable| 2 B BE   |
+----------+------+-----+----------------+---------+----------+
```

### CRC Configuration

- Algorithm: CRC-16/CCITT-FALSE.
- Polynomial: `0x1021`.
- Initial value: `0xFFFF`.
- CRC byte order: Big-endian.
- Validation test: `"123456789"` produces `0x29B1`.

Maximum accepted payload length: 2048 bytes.

The parser must validate frame length and CRC and recover from corrupted or incomplete frames by rescanning for the synchronization sequence.

### Message Types

| Type | Function |
|---|---|
| `0x01` | Microphone PCM |
| `0x02` | Speaker PCM |
| `0x03` | PTT |
| `0x04` | Mode |
| `0x05` | Status |
| `0x10` | LoRa RX |
| `0x11` | LoRa TX request |
| `0x12` | LoRa TX result |

### Heartbeat Status Codes

| Code | Meaning |
|---|---|
| `0x01` | PING |
| `0x02` | PONG |
| `0x03` | READY |
| `0x04` | SHUTDOWN_REQ |
| `0x05` | SHUTDOWN_DONE |
| `0x06` | ERROR |

The ESP32 sends a PING every two seconds during an active session.

Three consecutive missed PONG responses indicate that the RK3576 is unresponsive.

---

## 7. Audio Processing and Buffering

The ESP32-S3 owns the microphone and speaker interfaces.

The RK3576 performs the primary speech processing.

### Audio Specifications

| Parameter | Specification |
|---|---|
| Sample rate | 16,000 Hz |
| Channels | Mono |
| Bit depth | 16-bit |
| Encoding | Signed PCM |
| Byte order | Little-endian |
| Frame size | 512 bytes |
| Frame duration | 16 ms |

### Buffering

A 60-second circular audio buffer is the initial design target.

Required capacity:

`16,000 × 2 × 60 = 1,920,000 bytes`

The main buffer is intended for ESP32-S3 PSRAM, with suitable DMA-capable internal RAM buffers for audio peripherals.

Buffer sizes and actual memory allocation must be validated against the ESP32-S3 firmware and hardware configuration.

---

## 8. Power-Aware AI Execution

The RK3576 is not intended to remain powered continuously.

The ESP32-S3 remains active during standby and maintains hardware control and LoRa availability.

### Startup sequence

1. User requests AI processing.
2. ESP32 enables the switched 5V converter.
3. RK3576 powers on.
4. Linux boots.
5. The AI application starts.
6. RK3576 reports READY.
7. Audio and AI processing begin.

### Shutdown sequence

1. ESP32 sends SHUTDOWN_REQ.
2. Linux stops active processing.
3. Filesystems are cleanly unmounted.
4. RK3576 reports SHUTDOWN_DONE.
5. The alive signal goes LOW.
6. ESP32 waits for the agreed grace period.
7. ESP32 disables the 5V converter.

The proposed inactivity timeout is approximately 3–5 minutes, subject to testing.

### Recovery

The system should handle:
- Failed startup.
- Missing READY signal.
- Missed heartbeat responses.
- Application crashes.
- Failed shutdown.
- Unexpected RK3576 disconnection.

LoRa communication and direct SOS must remain available when the AI processor fails.

---

## 9. Linux Software Architecture

The RK3576 runs the main AI application.

The proposed implementation uses C++ for the core application and Python for development, testing and simulation utilities.

### Software Components

| Module | Responsibility |
|---|---|
| `main` | Application lifecycle and coordination |
| `audio` | PCM processing, resampling and buffering |
| `stt` | Speech recognition |
| `tts` | Speech synthesis |
| `llm` | Local model inference |
| `intent` | Intent classification and routing |
| `emergency` | Emergency processing and safety logic |
| `knowledge_base` | Local information retrieval |
| `uart` | ESP32 communication |
| `communication` | Message handling and LoRa requests |
| `power` | Startup and shutdown coordination |
| `system` | Logging, status and recovery |

### Proposed Repository Structure

```text
V.O.I.D-Link/
│
├── README.md
│
├── ai/
│   ├── models/
│   │   ├── stt/
│   │   ├── tts/
│   │   └── llm/
│   │
│   ├── src/
│   │   ├── main/
│   │   ├── audio/
│   │   ├── stt/
│   │   ├── tts/
│   │   ├── llm/
│   │   ├── intent/
│   │   ├── emergency/
│   │   ├── knowledge_base/
│   │   ├── communication/
│   │   ├── uart/
│   │   └── power/
│   │
│   ├── simulator/
│   │   └── fake_rk3576/
│   │
│   ├── tests/
│   │   ├── unit/
│   │   ├── integration/
│   │   ├── uart/
│   │   ├── audio/
│   │   └── emergency/
│   │
│   ├── knowledge_base/
│   ├── scripts/
│   ├── config/
│   ├── docs/
│   └── CMakeLists.txt
│
└── hardware/
    └── [Hardware documentation and shared interfaces]
```

The exact directory layout may evolve as implementation progresses.

---

## 10. Development and Testing Environment

Initial development will take place on Fedora Linux.

The laptop will be used for:
- AI model experimentation.
- STT and TTS development.
- C++ application development.
- UART testing.
- Fake-RK3576 simulation.
- Automated testing.
- Debugging.

The final AI deployment target is the Radxa ROCK 4D with RK3576 and 8GB RAM.

### Fake-RK3576 Simulator

A Python-based simulator will be developed to emulate the RK3576 UART interface.

This will allow the ESP32 firmware to be tested before the actual AI hardware is integrated.

The simulator should support:
- UART frame reception.
- UART frame transmission.
- CRC validation.
- PCM frame testing.
- PING/PONG.
- READY and shutdown events.
- Error responses.
- Communication testing.

### Testing Priorities

| Test | Objective |
|---|---|
| STT accuracy | Measure speech recognition quality |
| TTS quality | Evaluate speech intelligibility |
| UART reliability | Validate framing and CRC |
| Audio latency | Measure end-to-end response time |
| LLM performance | Measure inference latency and memory |
| Emergency tests | Verify safe responses |
| Boot time | Measure cold boot to READY |
| Shutdown time | Measure clean shutdown |
| Power consumption | Measure idle, STT, LLM and TTS |
| Recovery | Test processor failure handling |

No performance figures should be considered verified until measured on the target hardware.

---

## 11. Development Roadmap

### Phase 1 — Laptop AI Prototype

- Set up Fedora development environment.
- Build sherpa-onnx.
- Integrate offline STT.
- Integrate offline TTS.
- Build basic PCM processing.
- Test offline speech recognition and synthesis.

**Milestone:** A complete offline speech input and spoken response pipeline.

### Phase 2 — Audio and UART Integration

- Implement UART framing.
- Implement CRC validation.
- Build the fake-RK3576 simulator.
- Integrate PCM transfer.
- Test ESP32-to-RK3576 communication.
- Validate audio buffering.

**Milestone:** ESP32 and AI software communicate reliably over UART.

### Phase 3 — Local LLM Integration

- Prepare Qwen2.5-1.5B-Instruct.
- Evaluate RKLLM compatibility.
- Convert and quantize the model as supported.
- Deploy on RK3576.
- Implement intent recognition.
- Implement response generation.

**Milestone:** Offline conversational AI running on the target hardware.

### Phase 4 — Intelligent Communication

- Implement message preparation.
- Implement user confirmation.
- Integrate LoRa message requests.
- Handle message delivery results.
- Test two-device communication.

**Milestone:** AI-assisted communication between two devices.

### Phase 5 — Emergency Intelligence

- Build the emergency knowledge base.
- Implement retrieval.
- Implement emergency classification.
- Add safety rules.
- Create and validate emergency test scenarios.
- Integrate structured ALERT messages.

**Milestone:** Local emergency assistance and emergency communication.

### Phase 6 — Final Integration and Optimization

- Integrate all components.
- Test on both handheld devices.
- Optimize model execution.
- Measure latency and power.
- Validate startup and shutdown.
- Test recovery and offline operation.

**Milestone:** Two independently operating V.O.I.D Link devices.

---

## 12. Responsibilities and Project Boundaries

This repository documents the AI and Linux software subsystem that I am responsible for developing.

### Himanshu — AI/ML and Linux Software

Responsibilities:

- Offline STT integration.
- Offline TTS integration.
- Local LLM integration.
- AI intent recognition.
- Emergency knowledge system.
- AI application development.
- Linux-side UART service.
- Fake-RK3576 simulator.
- AI model optimization.
- RK3576 deployment.
- Integration testing of the AI subsystem.

### Divyanshu — ESP32 and LoRa Subsystem

The broader architecture depends on a separate embedded subsystem responsible for:

- ESP32-S3 firmware.
- SX1262 LoRa integration.
- Radio packet protocol.
- Fragmentation and reassembly.
- Acknowledgements.
- Physical hardware controls.
- Audio peripheral interfaces.
- Direct SOS and ALERT transmission.
- Battery monitoring and power control.

The AI subsystem communicates with this subsystem through the documented UART interface.

The hardware and firmware implementation is not the primary scope of this repository's AI software work.

---

## 13. Current Development Status

**Project status: Architecture and initial implementation planning**

| Component | Status |
|---|---|
| Overall architecture | Defined |
| Dual-processor architecture | Defined |
| STT model selection | Initial candidate selected |
| TTS model selection | Initial candidate selected |
| LLM selection | Initial candidate selected |
| UART interface | Working specification |
| AI application | Pending implementation |
| STT integration | Pending implementation |
| TTS integration | Pending implementation |
| LLM integration | Pending implementation |
| Emergency knowledge system | Pending implementation |
| Fake-RK3576 simulator | Pending implementation |
| RK3576 deployment | Pending hardware validation |
| Complete two-device integration | Pending |

The architecture is not the same as a completed implementation. Model compatibility, performance, power consumption and hardware integration must be validated during development.

---

## 14. Design Philosophy

V.O.I.D Link is being developed around one central principle:

**Communication and essential emergency functionality should not depend on internet infrastructure.**

The AI should be local, the communication should be independent of cellular networks, and each handheld device should be capable of operating independently.

The goal is not simply to create another walkie-talkie or a portable chatbot.

The goal is to combine intelligent offline assistance with independent wireless communication in a single handheld system.

---

## 15. References and Development Resources

### Speech Recognition and Synthesis

- [sherpa-onnx](https://github.com/k2-fsa/sherpa-onnx)
- [sherpa-onnx Documentation](https://k2-fsa.github.io/sherpa/onnx/)
- [Piper TTS](https://github.com/OHF-Voice/piper1-gpl)

### Language Models and Edge AI

- [Qwen2.5](https://github.com/QwenLM/Qwen2.5)
- [RKLLM Toolkit](https://github.com/airockchip/rknn-llm)
- [Radxa Documentation](https://docs.radxa.com/)

### Embedded Communication

- [ESP-IDF](https://github.com/espressif/esp-idf)
- [Semtech SX126x Resources](https://www.semtech.com/products/wireless-rf/lora-connect/sx1262)

---

<p align="center">
  <strong>V.O.I.D Link</strong>
  <br/>
  <em>Intelligent Communication. Independent Operation. Offline by Design.</em>
</p>

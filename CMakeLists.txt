cmake_minimum_required(VERSION 3.16)
project(void_link_ai VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Build types
if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release)
endif()

# Compiler options
if(CMAKE_CXX_COMPILER_ID STREQUAL "GNU" OR CMAKE_CXX_COMPILER_ID STREQUAL "Clang")
    set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -Wall -Wextra -Wpedantic -Werror")
    if(CMAKE_BUILD_TYPE STREQUAL "Debug")
        set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -g -O0 -fsanitize=address -fno-omit-frame-pointer")
    else()
        set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -O3 -DNDEBUG")
    endif()
endif()

# Find packages
find_package(Threads REQUIRED)

# Use nlohmann/json as header-only (single header)
# We'll include it directly from the source
include_directories(${CMAKE_SOURCE_DIR}/external/nlohmann_json/single_include)

# Use local pybind11
add_subdirectory(${CMAKE_SOURCE_DIR}/external/pybind11)

# Optional: ONNX Runtime for sherpa-onnx (will be found at build time on target)
# find_package(onnxruntime REQUIRED)

# Project configuration
configure_file(configs/void_link_config.json.in configs/void_link_config.json @ONLY)

# Include directories
include_directories(${CMAKE_CURRENT_SOURCE_DIR}/src)

# Source files
set(CORE_SOURCES
    src/core/application.cpp
    src/core/configuration.cpp
)

set(UART_SOURCES
    src/uart/frame_parser.cpp
    src/uart/protocol.cpp
    src/uart/uart_manager.cpp
    src/uart/heartbeat.cpp
)

set(AUDIO_SOURCES
    src/audio/audio_manager.cpp
    src/audio/pcm_buffer.cpp
    src/audio/resampler.cpp
)

set(STT_SOURCES
    src/ai/stt/stt_engine.cpp
    src/ai/stt/vosk_stt.cpp
)

set(TTS_SOURCES
    src/ai/tts/tts_engine.cpp
    src/ai/tts/pyttsx3_tts.cpp
)

# Update AI sources
set(AI_SOURCES
    ${STT_SOURCES}
    ${TTS_SOURCES}
    src/ai/llm/llm_engine.cpp
    src/ai/vad/vad_engine.cpp
)

set(EMERGENCY_SOURCES
    src/emergency/emergency_manager.cpp
    src/emergency/knowledge_base.cpp
    src/emergency/retrieval.cpp
    src/emergency/safety_rules.cpp
)

set(COMMUNICATION_SOURCES
    src/communication/message_manager.cpp
)

set(POWER_SOURCES
    src/power/power_manager.cpp
)

set(MAIN_SOURCES
    src/main.cpp
)

add_executable(void_link_ai
    ${MAIN_SOURCES}
    ${CORE_SOURCES}
    ${UART_SOURCES}
    ${AUDIO_SOURCES}
    ${AI_SOURCES}
    ${EMERGENCY_SOURCES}
    ${COMMUNICATION_SOURCES}
    ${POWER_SOURCES}
)

target_link_libraries(void_link_ai PRIVATE Threads::Threads pybind11::module)

# Find Vosk
find_library(VOSK_LIB vosk)
if(VOSK_LIB)
    target_link_libraries(void_link_ai PRIVATE ${VOSK_LIB})
else()
    message(WARNING "Vosk library not found, STT may not work")
endif()

# Find Python (use pybind11's python detection instead of find_package Python3)
# target_link_libraries(void_link_ai PRIVATE Python3::Python)

# Install target
install(TARGETS void_link_ai DESTINATION bin)

# Tests
enable_testing()
add_subdirectory(tests)

# Installation of config
install(FILES ${CMAKE_CURRENT_BINARY_DIR}/configs/void_link_config.json DESTINATION etc/void_link)
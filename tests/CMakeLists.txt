# Tests for V.O.I.D Link AI

set(TEST_COMMON_SOURCES
    ../src/uart/protocol.cpp
    ../src/uart/frame_parser.cpp
    ../src/audio/pcm_buffer.cpp
    ../src/audio/resampler.cpp
    ../src/core/configuration.cpp
)

# Protocol Unit Tests
add_executable(test_protocol
    unit/test_protocol.cpp
    ${TEST_COMMON_SOURCES}
)
target_link_libraries(test_protocol PRIVATE Threads::Threads pybind11::module)
add_test(NAME test_protocol COMMAND test_protocol)

# Audio Unit Tests
add_executable(test_audio
    unit/test_audio.cpp
    ${TEST_COMMON_SOURCES}
)
target_link_libraries(test_audio PRIVATE Threads::Threads pybind11::module)
add_test(NAME test_audio COMMAND test_audio)

# Emergency Unit Tests
add_executable(test_emergency
    unit/test_emergency.cpp
    ../src/emergency/knowledge_base.cpp
    ../src/emergency/safety_rules.cpp
    ../src/emergency/retrieval.cpp
    ../src/emergency/emergency_manager.cpp
    ${TEST_COMMON_SOURCES}
)
target_link_libraries(test_emergency PRIVATE Threads::Threads pybind11::module)
add_test(NAME test_emergency COMMAND test_emergency)
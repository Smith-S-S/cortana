# Testing Patterns

**Analysis Date:** 2026-03-11

## Test Framework

**Runner:**
- Not detected
- This is an embedded ESP32 application. No traditional unit test framework (Google Test, Catch2, etc.) found.

**Assertion Library:**
- Not applicable - uses standard C `assert()` macro for critical validations during development/initialization

**Run Commands:**
- Not applicable - project uses ESP-IDF build system (idf.py build)
- No test runner commands configured

## Test File Organization

**Location:**
- No dedicated test directory structure found
- No separate test files (*.test.cc, *.spec.cc, *_test.cpp) in the codebase
- Testing appears to be hardware-based (on-device testing with ESP32)

**Naming:**
- Not applicable

**Structure:**
- Not applicable

## Testing Approach

**Hardware-Based Testing:**

This is an embedded firmware project for ESP32 microcontrollers. Testing is performed through:

1. **On-Device Functional Testing:**
   - Audio processing tested through actual microphone input and speaker output
   - State machine transitions validated during device operation
   - Network connectivity tested with real WiFi connections
   - Protocol communication tested with actual servers

2. **Configuration-Based Testing:**
   - Different audio codec implementations tested by selecting board variants through Kconfig
   - Conditional compilation: `#if CONFIG_USE_AUDIO_PROCESSOR` selects between `AfeAudioProcessor` and `NoAudioProcessor`
   - Example from `audio_service.cc`:
   ```cpp
   #if CONFIG_USE_AUDIO_PROCESSOR
   #include "processors/afe_audio_processor.h"
   #else
   #include "processors/no_audio_processor.h"
   #endif

   #if CONFIG_IDF_TARGET_ESP32S3 || CONFIG_IDF_TARGET_ESP32P4
   #include "wake_words/afe_wake_word.h"
   #include "wake_words/custom_wake_word.h"
   #else
   #include "wake_words/esp_wake_word.h"
   #endif
   ```

3. **Debug Mode Testing:**
   - Audio debugger available: `#if CONFIG_USE_AUDIO_DEBUGGER` enables UDP streaming of audio data to external server for analysis
   - Located: `main/audio/processors/audio_debugger.h` and `main/audio/processors/audio_debugger.cc`
   - Configuration via `CONFIG_AUDIO_DEBUG_UDP_SERVER` environment variable

4. **Logging-Based Validation:**
   - ESP-IDF logging (`esp_log.h`) used for runtime observation
   - Each module defines TAG for consistent log identification
   - Log levels: `ESP_LOGI()`, `ESP_LOGW()`, `ESP_LOGE()`, `ESP_LOGD()`

## Assertion Pattern

**Critical Initialization Assertions:**

The codebase uses `assert()` extensively during audio codec initialization to validate critical resource allocation:

```cpp
// From box_audio_codec.cc
audio_codec_i2s_cfg_t i2s_cfg = {
    .port = I2S_NUM_0,
    .rx_handle = rx_handle_,
    .tx_handle = tx_handle_,
};
data_if_ = audio_codec_new_i2s_data(&i2s_cfg);
assert(data_if_ != NULL);

// Output codec interface
out_codec_if_ = es8311_codec_new(&es8311_cfg);
assert(out_codec_if_ != NULL);

// Input codec interface
in_codec_if_ = es7210_codec_new(&es7210_cfg);
assert(in_codec_if_ != NULL);
```

**Pattern:** Assertions validate that critical resource allocation succeeded. Failures indicate:
- Hardware initialization problems
- Device tree configuration issues
- Memory exhaustion on embedded system

**What gets asserted:**
- Non-null codec interface pointers from `audio_codec_new_*()` calls
- Hardware handle validity
- Sample rate consistency: `assert(input_sample_rate_ == output_sample_rate_)`

## Health Check Testing

**System Health Monitoring:**

Located in `application.cc`, periodic validation of system health:

```cpp
// From Application::Run() - clock tick handler
if (bits & MAIN_EVENT_CLOCK_TICK) {
    clock_ticks_++;
    auto display = Board::GetInstance().GetDisplay();
    display->UpdateStatusBar();

    // Print debug info every 10 seconds
    if (clock_ticks_ % 10 == 0) {
        SystemInfo::PrintHeapStats();
    }
}
```

**Patterns:**
- Heap statistics printed every 10 seconds to detect memory leaks
- Display status bar updated every clock tick for UI responsiveness
- Network timeout detection: `IsTimeout()` method in protocol (protocol.h line 94)

## Dummy/Mock Implementations

**Strategy Pattern for Testing:**

The codebase uses strategy pattern to provide mock implementations:

1. **Audio Codec Implementations:**
   - `DummyAudioCodec` - provides no-op implementation
   - `NoAudioCodec` variants - for systems without audio hardware
   - Located: `main/audio/codecs/`
   - Used when hardware codec is not available

   ```cpp
   // From dummy_audio_codec.cc
   int DummyAudioCodec::Read(int16_t* dest, int samples) {
       return 0;
   }

   int DummyAudioCodec::Write(const int16_t* data, int samples) {
       return 0;
   }
   ```

2. **Audio Processor Implementations:**
   - `AfeAudioProcessor` - with audio front-end (AFE) DSP
   - `NoAudioProcessor` - minimal processor for testing
   - Located: `main/audio/processors/`
   - Selection via `#if CONFIG_USE_AUDIO_PROCESSOR`

3. **Asset Loading Strategies:**
   - `LvglStrategy` - loads assets from LVGL
   - `EmoteStrategy` - loads assets from emote display
   - Located: `main/assets.h`
   - Selection via `#if HAVE_LVGL`

   ```cpp
   // From assets.cc constructor
   Assets::Assets() {
   #if HAVE_LVGL
       strategy_ = std::make_unique<Assets::LvglStrategy>();
   #else
       strategy_ = std::make_unique<Assets::EmoteStrategy>();
   #endif
       InitializePartition();
   }
   ```

## Callback Testing Pattern

**Callback Registration for Behavior Validation:**

The application uses callback-based event system that allows testing of event handlers:

```cpp
// From application.cc Initialize()
AudioServiceCallbacks callbacks;
callbacks.on_send_queue_available = [this]() {
    xEventGroupSetBits(event_group_, MAIN_EVENT_SEND_AUDIO);
};
callbacks.on_wake_word_detected = [this](const std::string& wake_word) {
    xEventGroupSetBits(event_group_, MAIN_EVENT_WAKE_WORD_DETECTED);
};
callbacks.on_vad_change = [this](bool speaking) {
    xEventGroupSetBits(event_group_, MAIN_EVENT_VAD_CHANGE);
};
audio_service_.SetCallbacks(callbacks);

// State change listeners
state_machine_.AddStateChangeListener([this](DeviceState old_state, DeviceState new_state) {
    xEventGroupSetBits(event_group_, MAIN_EVENT_STATE_CHANGED);
});
```

**Testing Approach:**
- Register callbacks that set event bits
- Event bits are checked in main loop: `xEventGroupWaitBits(event_group_, ...)`
- Allows testing of component interactions through the event system

## Coverage

**Requirements:**
- Not enforced - no code coverage tools configured for embedded project

**View Coverage:**
- Not applicable - no coverage reports generated

## Test Types

**Unit Tests:**
- Not implemented - embedded firmware focuses on integration testing
- Codec implementations can be tested by selecting different hardware via Kconfig

**Integration Tests:**
- Entire device firmware operates as integrated system
- Test cycle: configure device -> build -> flash to ESP32 -> observe behavior through logs and display
- Network protocol tested with real server connections
- Audio pipeline tested with actual hardware I/O

**E2E Tests:**
- Not formal E2E framework, but device operation represents full end-to-end workflow:
  1. User activation (button press/wake word)
  2. Network connection
  3. Audio capture and processing
  4. Opus encoding
  5. Network transmission
  6. Server response handling
  7. Audio decoding and playback

- Example test scenario (implicit in code):
  ```
  1. Device boots -> checks network
  2. Network available -> initiates activation
  3. Activation succeeds -> enters idle state
  4. Wake word detected -> opens audio channel
  5. Audio captures -> encodes -> sends
  6. Server responds -> decodes -> plays
  7. VAD detects silence -> closes channel
  ```

## Manual Testing Checklist (Implicit)

Based on code analysis, typical testing covers:

**Audio I/O:**
- Microphone input captured correctly
- Audio processing (AFE) working
- Audio encoding (Opus) producing valid packets
- Speaker output plays decoded audio
- Volume control working at 0-100%

**State Transitions:**
- Device enters correct states: Starting → Activating → Idle → Listening → Speaking
- State change callbacks triggered
- LED/display updates reflect state

**Network:**
- WiFi connection established
- Network reconnection after disconnection
- Protocol connection successful (MQTT or WebSocket)
- Timeout detection when server unresponsive

**Audio Processing:**
- Wake word detection working
- Voice Activity Detection (VAD) detecting speech correctly
- Echo cancellation (if enabled) not distorting audio
- Sample rate conversion when needed

## Known Testing Limitations

1. **No unit test framework** - Complex components like audio processing, protocol handling, state machine tested only through full device integration

2. **Hardware dependency** - Cannot test on desktop without significant mocking
   - Audio codec implementations require specific hardware
   - I2C/SPI communication with real hardware devices
   - FreeRTOS task scheduling

3. **No formal test suite** - Testing relies on:
   - Manual operation and observation
   - Log analysis
   - Hardware debugging interfaces

4. **Board-specific variance** - Different ESP32 boards have different:
   - Audio codecs (ES8311, ES8374, ES8388, ES8389, etc.)
   - Display drivers (LCD_DISPLAY, EMOTE_DISPLAY)
   - Sensor availability
   - Testing must be repeated per board variant

## Debugging Features

**Audio Debugger (Optional):**
- `main/audio/processors/audio_debugger.h`
- `main/audio/processors/audio_debugger.cc`
- Enabled via `CONFIG_USE_AUDIO_DEBUGGER`
- Streams audio data via UDP to external analysis server
- Configuration: `CONFIG_AUDIO_DEBUG_UDP_SERVER` environment variable

**System Information Logging:**
- Heap statistics printed periodically
- Memory usage tracked via `SystemInfo::PrintHeapStats()`
- Helps identify memory leaks and resource exhaustion

**Board-Specific Debug Modes:**
- Some board implementations have conditional debug logging
- Example: `#ifdef CONFIG_XIAOZHI_ENABLE_CAMERA_DEBUG_MODE` in `esp_video.cc`
- Enables additional trace logging for camera subsystem

---

*Testing analysis: 2026-03-11*

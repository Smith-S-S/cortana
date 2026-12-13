# Codebase Concerns

**Analysis Date:** 2026-03-11

## Tech Debt

**Incomplete Power Save Implementation:**
- Issue: ML307 modem board lacks power save level implementation
- Files: `main/boards/common/ml307_board.cc` (line 182)
- Impact: Power save levels are ignored for ML307 devices, leading to higher power consumption
- Fix approach: Implement SetPowerSaveLevel() method for ML307 to switch modem between normal and low-power modes based on level parameter

**Incomplete LCD Display Driver Support:**
- Issue: ST7123 LCD display driver (MIPI DSI) has critical functions disabled/commented out
- Files: `main/boards/m5stack-tab5/esp_lcd_st7123.c` (lines 195-276)
- Impact: Mirror, invert_color, disp_on_off, and sleep functions are NOPs - display control incomplete
- Fix approach: Uncomment and properly test display control commands; coordinate with M5Stack Tab5 board integration

**Unimplemented Play Button Handler:**
- Issue: Play button on ESP32S3 Korvo2 V3 board has empty TODO implementation
- Files: `main/boards/esp32s3-korvo2-v3/esp32s3_korvo2_v3_board.cc` (line 248)
- Impact: Play button click produces log message but no actual functionality
- Fix approach: Define and implement play button action (resume playback, play preset audio, etc.)

## Known Bugs

**LoadProhibited Crash in OttoEmojiDisplay (FIXED):**
- Symptoms: ESP32 crashes with LoadProhibited exception during OttoEmojiDisplay initialization
- Files: `main/boards/otto-robot/otto_emoji_display.cc` (constructor)
- Trigger: Calling SetTheme() inside OttoEmojiDisplay constructor
- Status: Fixed in commit 332c652 - SetTheme call removed from constructor to prevent crash
- Lesson: SetTheme() acquires DisplayLockGuard internally; cannot be called during construction when parent class SetupUI() also needs locks

**Potential Null Pointer Dereference in strcpy():**
- Issue: Unsafe strcpy() used without length checking in multiple locations
- Files: `main/display/emote_display.cc` (line 152)
- Trigger: If strlen(content) returns very large value and buffer allocation uses that size, subsequent strcpy could exceed allocated space
- Current mitigation: strlen() check before allocation, but strcpy() itself is unsafe
- Fix approach: Replace strcpy() with strncpy() or std::string for bounds safety

## Security Considerations

**Unsafe String Operations:**
- Risk: strcpy() operations in emote display and other modules could lead to buffer overflows
- Files: `main/display/emote_display.cc` (line 152), `main/boards/otto-robot/otto_controller.cc` (line 470)
- Current mitigation: Size checks before allocation, but strcpy() still used unsafely
- Recommendations:
  - Replace strcpy() with strncpy() throughout codebase
  - Use std::string for heap-allocated strings where possible
  - Add bounds checking in string manipulation functions

**Potential Memory Leak in EmoteDisplay:**
- Risk: new char[] allocated but not guaranteed to be freed if exception occurs
- Files: `main/display/emote_display.cc` (lines 151-155)
- Current mitigation: try-catch block not present, but strcpy() is immediate and delete[] follows closely
- Recommendations: Use std::unique_ptr or std::string to guarantee cleanup

**Weak I2C Error Handling:**
- Risk: Many I2C operations use ESP_ERROR_CHECK which will crash on error rather than graceful recovery
- Files: Multiple board files (e.g., `main/boards/esp32s3-korvo2-v3/esp32s3_korvo2_v3_board.cc`)
- Current mitigation: Some error checks use ESP_ERROR_CHECK_WITHOUT_ABORT for audio codecs
- Recommendations: Add proper error handling with fallback behaviors for non-critical peripherals

## Performance Bottlenecks

**Memory Allocation in Hot Paths:**
- Problem: dynamic memory allocation in SetChatMessage() creates new char[] for every system message
- Files: `main/display/emote_display.cc` (lines 150-155)
- Cause: newline character replacement requires mutable buffer
- Improvement path: Pre-allocate buffer pool or use stack-based buffer for message processing; avoid per-message malloc

**Lock Contention in Display Operations:**
- Problem: DisplayLockGuard with 30-second timeout could block if display is busy
- Files: `main/display/display.h` (line 67)
- Cause: All display operations must acquire exclusive lock, including high-frequency operations
- Improvement path: Consider read-write locks or lock-free data structures for display buffer updates

**Excessive Task Creation for Audio Processing:**
- Problem: Multiple xTaskCreate() calls in AudioService create new tasks for each processing stage
- Files: `main/audio/audio_service.cc` (lines 133-165)
- Cause: Each callback creates dedicated task instead of using task pool
- Improvement path: Implement task pool for audio processing stages

## Fragile Areas

**OttoEmojiDisplay Initialization:**
- Files: `main/boards/otto-robot/otto_emoji_display.cc`
- Why fragile: Complex initialization sequence with lock management; SetTheme() and SetupUI() must be called in specific order without deadlock
- Safe modification: Always acquire DisplayLockGuard before calling display methods; test initialization sequence thoroughly with different lock timing scenarios
- Test coverage: Constructor and SetupUI() path should have lock contention tests

**Board-Specific Audio Codec Initialization:**
- Files: Multiple board files (e.g., `main/boards/esp32s3-korvo2-v3/esp32s3_korvo2_v3_board.cc` lines 411-425)
- Why fragile: Static instance returned by GetAudioCodec() creates singleton with lazy initialization; if multiple threads call GetAudioCodec() concurrently before initialization completes, race condition can occur
- Safe modification: Protect static initialization with mutex or use std::call_once
- Test coverage: Add concurrent access tests to audio codec getters

**Touch and ADC Button Configuration:**
- Files: `main/boards/esp32s3-korvo2-v3/esp32s3_korvo2_v3_board.cc` (lines 189-278)
- Why fragile: ADC voltage ranges for button detection use hardcoded values (e.g., 2310-2510 mV) with no tolerance for hardware variation or temperature drift
- Safe modification: Add calibration routines and dynamic range adjustment; log button readings during startup
- Test coverage: Validate across temperature range and with multiple hardware samples

## Scaling Limits

**Memory Usage with Multiple Assets:**
- Current capacity: ESP32 devices typically have 520KB SRAM (minus OS overhead = ~250KB available)
- Limit: Large GIF emoji collections or multiple simultaneous loaded assets can consume heap quickly
- Scaling path: Implement asset streaming/paging from flash, reduce in-memory emoji cache size, use external PSRAM efficiently

**Audio Buffer Management:**
- Current capacity: Fixed buffers for audio input/output in various codec implementations
- Limit: Cannot handle sample rate or channel changes without restart
- Scaling path: Implement dynamic buffer resizing, support runtime sample rate negotiation

**Display Refresh Rate Limitations:**
- Current capacity: LVGL running at 30 FPS with 60MHz SPI clock
- Limit: High-resolution displays (>1280x720) would exceed available memory and processing
- Scaling path: Implement partial frame updates, reduce color depth for large displays

## Dependencies at Risk

**LVGL Version Dependency:**
- Risk: Heavy dependency on LVGL for display rendering; upgrading LVGL could break custom theme implementations
- Impact: OttoEmojiDisplay, LvglDisplay, and all themed displays depend on LVGL internals
- Migration plan: Create display abstraction layer to decouple from LVGL specifics; implement adapter pattern for theme management

**ESP-IDF Version Compatibility:**
- Risk: Code uses version-specific features (e.g., IDF 5.0+ ADC API in line 192 of korvo2_v3_board.cc)
- Impact: Cannot easily downgrade to older ESP-IDF versions
- Migration plan: Maintain compatibility shim layer for ESP-IDF version differences; add version detection and fallback implementations

## Missing Critical Features

**Power Save State Machine:**
- Problem: ML307 boards cannot enter low-power modes; no unified power state management
- Blocks: IoT deployments requiring battery operation with extended runtime
- Recommendation: Implement comprehensive power state machine with synchronized wake-up handling across all subsystems

**Graceful Degradation on Peripheral Failure:**
- Problem: Missing peripherals (camera, touch, etc.) cause hard crashes rather than disabling features
- Blocks: Devices with optional/failed components cannot continue operating in degraded mode
- Recommendation: Add peripheral detection and feature-flag system to allow operation without non-critical hardware

**Audio Format Codec Support:**
- Problem: Limited to specific audio codecs (ES8311, ES8388, etc.); no abstraction for different audio input sources
- Blocks: Cannot easily add support for new microphone types or audio interfaces
- Recommendation: Implement codec factory pattern with pluggable audio processor backends

## Test Coverage Gaps

**Lock/Concurrency Correctness:**
- What's not tested: DisplayLockGuard deadlock scenarios, concurrent audio processing, simultaneous UI updates
- Files: `main/display/display.h`, `main/audio/audio_service.cc`
- Risk: Race conditions and deadlocks in multi-threaded scenarios only appear under stress
- Priority: High - concurrency bugs are difficult to debug in production

**Board-Specific Hardware Integration:**
- What's not tested: Power sequencing, pin initialization order, I2C bus conflicts, SPI timing
- Files: All files in `main/boards/*/`
- Risk: Hardware integration issues appear only on specific board variants
- Priority: High - board issues affect user experience significantly

**Memory Leak Detection:**
- What's not tested: Long-running memory allocation/deallocation cycles, FreeRTOS heap fragmentation
- Files: Throughout codebase with dynamic allocation
- Risk: Memory leaks only manifest after extended operation
- Priority: Medium - harder to detect but important for long-running applications

**Error Path Coverage:**
- What's not tested: I2C communication failures, timeout scenarios, OTA update failures, network disconnections
- Files: `main/boards/common/ml307_board.cc`, `main/ota.cc`, `main/audio/audio_service.cc`
- Risk: Unhandled error conditions cause undefined behavior
- Priority: Medium - error cases are critical for robustness

---

*Concerns audit: 2026-03-11*

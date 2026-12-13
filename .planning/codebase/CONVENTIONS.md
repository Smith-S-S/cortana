# Coding Conventions

**Analysis Date:** 2026-03-11

## Naming Patterns

**Files:**
- Headers use `.h` extension: `audio_codec.h`, `application.h`
- Implementation uses `.cc` extension: `audio_codec.cc`, `application.cc`
- Header guards use uppercase with underscores: `#ifndef _APPLICATION_H_`, `#ifndef AUDIO_CODEC_H`
- Class names use CamelCase: `AudioCodec`, `AudioService`, `Application`, `BoxAudioCodec`
- Directories use lowercase with hyphens: `audio/`, `boards/`, `protocols/`, `audio/codecs/`, `audio/processors/`

**Functions:**
- Member functions use camelCase: `GetInstance()`, `SetOutputVolume()`, `InputData()`, `OutputData()`
- Private helper functions use camelCase with descriptive names: `HandleNetworkConnectedEvent()`, `ContinueOpenAudioChannel()`, `CheckAssetsVersion()`
- Lambda functions used for callbacks: seen in `Initialize()` and event handling

**Variables:**
- Member variables use trailing underscore: `audio_service_`, `protocol_`, `event_group_`, `codec_`
- Local variables use snake_case: `bits`, `clock_timer_handle_`, `audio_codec`
- Constants use UPPER_CASE: `MAIN_EVENT_SCHEDULE`, `AUDIO_CODEC_DMA_DESC_NUM`, `OPUS_FRAME_DURATION_MS`
- Boolean member variables prefix with descriptive adjective: `duplex_`, `input_reference_`, `input_enabled_`, `output_enabled_`, `has_server_time_`, `aborted_`
- Pointers explicitly checked: `if (event_group_ != nullptr)`, `if (clock_timer_handle_ != nullptr)`

**Types:**
- Enums use lowercase with k prefix: `kAecOff`, `kAecOnDeviceSide`, `kDeviceStateStarting`, `kListeningModeAutoStop`
- Struct names use CamelCase: `AudioServiceCallbacks`, `AudioStreamPacket`, `BinaryProtocol2`, `BinaryProtocol3`
- Template/generic types follow STL conventions: `std::vector<int16_t>`, `std::unique_ptr<Protocol>`, `std::function<void()>`

## Code Style

**Formatting:**
- Tool: clang-format (configuration in `.clang-format`)
- Column limit: 100 characters
- Indent width: 4 spaces
- No tabs (UseTab: Never)
- Brace style: Attach style (opening brace on same line)
- AllowShortFunctionsOnASingleLine: All

**Example from `application.h`:**
```cpp
class Application {
public:
    static Application& GetInstance() {
        static Application instance;
        return instance;
    }
    // Delete copy constructor and assignment operator
    Application(const Application&) = delete;
    Application& operator=(const Application&) = delete;
```

**Linting:**
- Based on Google C++ style guide (BasedOnStyle: Google)
- Include blocks preserved (IncludeBlocks: Preserve)
- Include categories:
  1. ESP-IDF headers: `<esp_*.h>`, `<driver/*.h>`
  2. System headers: `<*.h>`
  3. C++ standard library: `<...>` (Priority 3)
  4. Project headers: `"..."` (Priority 4)

**Example from application.cc:**
```cpp
#include "application.h"
#include "board.h"
#include "display.h"
#include "system_info.h"
#include <cstring>
#include <esp_log.h>
#include <cJSON.h>
#include <driver/gpio.h>
```

## Import Organization

**Order (in practice):**
1. Local project headers (relative includes with quotes): `#include "application.h"`
2. Board/system headers: `#include "board.h"`, `#include "display.h"`
3. Protocol/service headers: `#include "audio_service.h"`, `#include "mqtt_protocol.h"`
4. C++ standard library: `#include <string>`, `#include <mutex>`, `#include <deque>`
5. FreeRTOS: `#include <freertos/FreeRTOS.h>`, `#include <freertos/task.h>`
6. ESP-IDF: `#include <esp_log.h>`, `#include <esp_timer.h>`
7. Vendor libraries: `#include <cJSON.h>`, `#include <driver/gpio.h>`

**Path Aliases:**
- No explicit path aliases detected. Uses relative includes within src structure
- Implicit hierarchy: `#include "protocol.h"` (in protocols/ subdirectory)

## Error Handling

**Patterns:**
- Null pointer checks with nullptr: `if (event_group_ != nullptr)`, `if (clock_timer_handle_ != nullptr)`
- Return value validation: Check for null before using ESP-IDF returns
- Assertions for critical initialization: `assert(data_if_ != NULL)` in audio codec initialization
- Exceptions not used (embedded C++ context)

**Example from audio_service.cc:**
```cpp
auto ret = esp_opus_dec_open(&opus_dec_cfg, sizeof(esp_opus_dec_cfg_t), &opus_decoder_);
if (opus_decoder_ == nullptr) {
    ESP_LOGE(TAG, "Failed to create audio decoder, error code: %d", ret);
} else {
    decoder_sample_rate_ = codec->output_sample_rate();
}
```

**Pattern: Constructor validation:**
```cpp
AudioService::AudioService() {
    event_group_ = xEventGroupCreate();
}

AudioService::~AudioService() {
    if (event_group_ != nullptr) {
        vEventGroupDelete(event_group_);
    }
    if (opus_encoder_ != nullptr) {
        esp_opus_enc_close(opus_encoder_);
    }
}
```

## Logging

**Framework:** ESP-IDF logging (`esp_log.h`)

**Patterns:**
- Each file defines `#define TAG "ComponentName"` at module level for consistent identification
- Four log levels used: `ESP_LOGI()` (info), `ESP_LOGW()` (warning), `ESP_LOGE()` (error), `ESP_LOGD()` (debug)

**Examples:**
```cpp
ESP_LOGI(TAG, "Network connected");
ESP_LOGW(TAG, "Activation task already running");
ESP_LOGE(TAG, "Too many retries, exit version check");
ESP_LOGE(TAG, "Failed to create audio decoder, error code: %d", ret);
```

**When to log:**
- State transitions: `ESP_LOGI(TAG, "Network connected")`
- Initialization failures: `ESP_LOGE(TAG, "Failed to create...")`
- Configuration issues: `ESP_LOGW(TAG, "Server sample rate %d does not match...")`
- Verbose operations: `ESP_LOGD()` for detailed traces

## Comments

**When to Comment:**
- Function-level documentation in headers using `/** ... */` style doxygen comments
- Inline comments for non-obvious logic (rare in observed codebase)
- Section comments for major code blocks

**JSDoc/TSDoc:**
- Doxygen-style comments used for public methods in headers:
```cpp
/**
 * Initialize the application
 * This sets up display, audio, network callbacks, etc.
 * Network connection starts asynchronously.
 */
void Initialize();

/**
 * Run the main event loop
 * This function runs in the main task and never returns.
 * It handles all events including network, state changes, and user interactions.
 */
void Run();
```

**Block comments:**
```cpp
// Main event bits
#define MAIN_EVENT_SCHEDULE             (1 << 0)
#define MAIN_EVENT_SEND_AUDIO           (1 << 1)

/*
 * There are two types of audio data flow:
 * 1. (MIC) -> [Processors] -> {Encode Queue} -> [Opus Encoder] -> {Send Queue} -> (Server)
 * 2. (Server) -> {Decode Queue} -> [Opus Decoder] -> {Playback Queue} -> (Speaker)
 */
```

## Function Design

**Size:** Generally under 50 lines per method. Longer methods (100+ lines) decomposed into private helper methods
- Example: `Application::Run()` handles event dispatch through multiple `Handle*Event()` private methods
- Example: `Application::ActivationTask()` contains activation workflow

**Parameters:**
- Use pass-by-reference for large data structures: `void OutputData(std::vector<int16_t>& data)`
- Use const references for read-only data: `const std::string&` in method signatures
- Use move semantics for ownership transfer: `std::unique_ptr<AudioStreamPacket> packet`

**Return Values:**
- Boolean returns for success/failure: `bool SetDeviceState(DeviceState state)`
- Void for operations with side effects: `void Initialize()`, `void Run()`
- Use modern C++ (C++17): `std::unique_ptr`, `std::function`, `auto` type deduction

**Example from application.h:**
```cpp
/**
 * Schedule a callback to be executed in the main task
 */
void Schedule(std::function<void()>&& callback);

/**
 * Alert with status, message, emotion and optional sound
 */
void Alert(const char* status, const char* message, const char* emotion = "", const std::string_view& sound = "");

bool SetDeviceState(DeviceState state);
```

## Module Design

**Exports:**
- Public interface exposed through header files (`.h`)
- Class with `GetInstance()` singleton pattern for major components: `Application::GetInstance()`, `Assets::GetInstance()`
- Private implementation in `.cc` files
- Private members use trailing underscore: `protocol_`, `audio_service_`, `state_machine_`

**Pattern - Singleton with RAII:**
```cpp
class Application {
public:
    static Application& GetInstance() {
        static Application instance;
        return instance;
    }
    Application(const Application&) = delete;
    Application& operator=(const Application&) = delete;

private:
    Application();
    ~Application();
};
```

**Barrel Files:**
- Not extensively used. Direct includes of specific headers preferred: `#include "audio_service.h"`
- Some cross-module dependencies visible (application.h includes multiple services)

## Inline Functions

**Usage:**
- Simple getters implemented as inline in headers:
```cpp
inline bool duplex() const { return duplex_; }
inline int input_sample_rate() const { return input_sample_rate_; }
inline bool IsVoiceDetected() const { return audio_service_.IsVoiceDetected(); }
```

**Pattern:**
- Const member accessors use `inline` keyword
- Non-trivial logic stays in `.cc` files

## Memory Management

**Patterns:**
- Smart pointers used extensively: `std::unique_ptr<Protocol>`, `std::unique_ptr<Ota>`
- FreeRTOS handle management (xEventGroupCreate, vEventGroupDelete)
- Explicit null checks before deletion: `if (clock_timer_handle_ != nullptr) { esp_timer_delete(...) }`
- RAII pattern used for resource cleanup: Destructors clean up FreeRTOS and ESP-IDF resources

**Example from application.h:**
```cpp
std::unique_ptr<Protocol> protocol_;
std::unique_ptr<Ota> ota_;
EventGroupHandle_t event_group_ = nullptr;
esp_timer_handle_t clock_timer_handle_ = nullptr;
```

## Preprocessor Macros

**Patterns:**
- Configuration macros from CMake/sdkconfig: `#if CONFIG_USE_DEVICE_AEC`
- Event bit definitions: `#define MAIN_EVENT_SCHEDULE (1 << 0)`
- Tag definitions for logging: `#define TAG "Application"`
- Complex macro functions for configuration:
```cpp
#define RATE_CVT_CFG(_src_rate, _dest_rate, _channel) \
    (esp_ae_rate_cvt_cfg_t) { \
        .src_rate = (uint32_t)(_src_rate), \
        ...
    }
```

---

*Convention analysis: 2026-03-11*

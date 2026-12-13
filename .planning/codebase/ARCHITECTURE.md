# Architecture

**Analysis Date:** 2026-03-11

## Pattern Overview

**Overall:** Event-driven, state machine-based embedded system with a hub-and-spoke message protocol

**Key Characteristics:**
- ESP32 microcontroller firmware written in C++17 for voice-enabled IoT devices
- Central event-driven main loop using FreeRTOS event groups for inter-task communication
- Strict device state machine with validated transitions between operational states
- Layered architecture separating hardware abstraction (Board), audio processing, communication protocols, and display rendering
- Asynchronous protocol handling (MQTT, WebSocket) for bidirectional communication with cloud server

## Layers

**Hardware Abstraction Layer (Board):**
- Purpose: Abstract hardware differences across 50+ device variants
- Location: `main/boards/` - Contains board-specific implementations plus common utilities
- Contains: Board subclasses, audio codec implementations, LED/display/camera drivers, network interfaces
- Depends on: ESP-IDF, device-specific drivers
- Used by: Application class for accessing all hardware peripherals

**Audio Processing Layer:**
- Purpose: Capture microphone input, encode to Opus, process wake words, decode speaker output
- Location: `main/audio/`
- Contains: AudioService, AudioCodec, Opus encoder/decoder, audio processors (AFE, VAD), wake word detection
- Depends on: esp_opus, esp_audio_enc, esp_ae_rate_cvt (resampling), board's audio codec
- Used by: Application (triggers events on wake word/VAD changes), Protocol (receives decoded audio from server)
- Threading: 3 dedicated tasks (AudioInputTask, AudioOutputTask, OpusCodecTask) with queue-based communication

**Display & UI Layer:**
- Purpose: Render device state, emotions, chat messages, status bar to LCD/OLED/emote displays
- Location: `main/display/`
- Contains: Display base class, LCD/OLED implementations, LVGL integration, emoji rendering, theme system
- Depends on: LVGL (if enabled), board's display driver
- Used by: Application (SetStatus, ShowNotification, SetChatMessage)
- Threading: Display updates use lock guard for thread-safe access

**Communication Protocol Layer:**
- Purpose: Manage bidirectional audio/JSON message exchange with cloud server
- Location: `main/protocols/`
- Contains: Protocol base class, MQTT and WebSocket implementations, BinaryProtocol2/3 format handling
- Depends on: mqtt client library, websocket library
- Used by: Application (sends audio packets, handles incoming JSON commands)
- State: Manages audio channel opening/closing, session IDs, server parameters (sample rate, frame duration)

**Device State Machine:**
- Purpose: Validate and enforce legal state transitions
- Location: `main/device_state_machine.h`, `main/device_state_machine.cc`
- Contains: DeviceStateMachine class with Observer pattern for state change listeners
- States: Unknown, Starting, WifiConfiguring, Idle, Connecting, Listening, Speaking, Upgrading, Activating, AudioTesting, FatalError
- Used by: Application to control device behavior transitions

**MCP Server Layer:**
- Purpose: Expose device capabilities and functions to external agents via Model Context Protocol
- Location: `main/mcp_server.h`, `main/mcp_server.cc`
- Contains: McpServer, McpTool, Property classes; handles tool registration and execution
- Used by: Application (common tools, user-only tools added during initialization)

**OTA & System Layer:**
- Purpose: Firmware versioning, activation challenges, firmware upgrades
- Location: `main/ota.h`, `main/ota.cc`, `main/system_info.h`, `main/system_info.cc`
- Contains: Ota class for version checking and upgrades, SystemInfo for device metadata
- Depends on: Http client library
- Used by: Application (checks versions, handles activation)

**LED Control Layer:**
- Purpose: Manage visual feedback through LED strips, RGB rings, or single LEDs
- Location: `main/led/`
- Contains: Led base class, CircularStrip (LED rings), GpioLed, SingleLed implementations
- Used by: Board subclasses to indicate device state (listening, speaking, error)

## Data Flow

**Microphone-to-Server Flow:**

1. Board's audio codec captures microphone data in AudioInputTask
2. Data flows through AudioService's audio_encode_queue for optional processing (AFE, VAD detection)
3. Opus encoder compresses PCM to 60ms frames in OpusCodecTask
4. Encoded packets pushed to audio_send_queue
5. Application woken by on_send_queue_available callback (sets MAIN_EVENT_SEND_AUDIO)
6. Application calls Protocol.SendAudio() to transmit to server over MQTT/WebSocket

**Server-to-Speaker Flow:**

1. Protocol receives incoming Opus packets and calls on_incoming_audio callback
2. AudioService.PushPacketToDecodeQueue() queues packets to audio_decode_queue
3. OpusCodecTask decodes Opus frames to PCM in audio_playback_queue
4. AudioOutputTask sends PCM to board's audio codec for speaker output
5. Optional resampling applied if server sample rate != codec output rate

**Event-Driven Wake Word Detection:**

1. WakeWord class (AFE or custom model based on chip) detects wake word in input stream
2. on_wake_word_detected callback triggered
3. MAIN_EVENT_WAKE_WORD_DETECTED set in application event group
4. Application handles in Run() loop: validates listening state, calls Protocol.SendWakeWordDetected()
5. Server responds with audio channel opening signal

**State Management:**

1. SetDeviceState() called to request transition
2. DeviceStateMachine.TransitionTo() validates against legal transitions
3. If valid, listeners notified via callback
4. MAIN_EVENT_STATE_CHANGED set in event group
5. Application.HandleStateChangedEvent() executes state-specific logic (e.g., stop audio on state change to Idle)

**State Management:**
- Device state kept atomic in DeviceStateMachine.current_state_
- State transitions validated before execution
- Observer pattern allows multiple components to react to state changes
- Application main loop processes all state transitions sequentially

## Key Abstractions

**Application (Singleton):**
- Purpose: Main orchestrator tying all components together
- Examples: `main/application.h`, `main/application.cc`
- Pattern: Singleton with private constructor, manual instance creation via GetInstance()
- Responsibilities: Initialize all subsystems, run main event loop, handle inter-component events

**Board (Factory Pattern):**
- Purpose: Provide platform-agnostic hardware interface
- Examples: `main/boards/common/board.h`, board subclasses like `main/boards/esp-box/esp-box.cc`
- Pattern: Virtual base class, board-specific subclasses created via factory function `create_board()`
- Provides: AudioCodec, Display, Led, Camera, NetworkInterface abstractions

**Protocol (Strategy Pattern):**
- Purpose: Abstract communication backend (MQTT vs WebSocket)
- Examples: `main/protocols/protocol.h`, `main/protocols/mqtt_protocol.cc`, `main/protocols/websocket_protocol.cc`
- Pattern: Virtual base class with platform-specific implementations
- Provides: Start, OpenAudioChannel, SendAudio, callback registration for incoming data

**AudioService (Manager):**
- Purpose: Orchestrate audio I/O and encoding/decoding
- Examples: `main/audio/audio_service.h`, `main/audio/audio_service.cc`
- Threading: 3 background tasks, thread-safe queues, condition variables for coordination
- Manages: Wake word detection, voice activity detection, audio encoding/decoding

**Display (Adapter):**
- Purpose: Abstract rendering to different display types
- Examples: `main/display/display.h`, `main/display/lcd_display.cc`, `main/display/oled_display.cc`
- Pattern: Virtual base class with implementations for LCD, OLED, and emote-style displays
- Provides: SetStatus, SetChatMessage, SetEmotion, UpdateStatusBar with lock-based thread safety

## Entry Points

**main.app_main():**
- Location: `main/main.cc`
- Triggers: Called by ESP-IDF bootloader as FreeRTOS entry point
- Responsibilities: Initialize NVS flash, create Application singleton, call Initialize() and Run()

**Application.Initialize():**
- Location: `main/application.cc`
- Triggers: Called once from app_main()
- Responsibilities: Set up board, display, audio service, protocol callbacks, state machine listeners; start periodic clock timer

**Application.Run():**
- Location: `main/application.cc`
- Triggers: Called from app_main(), never returns (blocking main loop)
- Responsibilities: Wait on event group for any of 12 event types, dispatch to appropriate handler (HandleWakeWordDetectedEvent, HandleNetworkConnectedEvent, etc.)
- Event bits: MAIN_EVENT_SCHEDULE, SEND_AUDIO, WAKE_WORD_DETECTED, VAD_CHANGE, ERROR, ACTIVATION_DONE, CLOCK_TICK, NETWORK_CONNECTED/DISCONNECTED, TOGGLE_CHAT, START/STOP_LISTENING, STATE_CHANGED

## Error Handling

**Strategy:** Exception-free error handling with return codes and error callbacks

**Patterns:**
- Protocol errors trigger on_network_error callback, Application displays alert
- Audio encoding/decoding failures logged with ESP_LOGE, service continues operation
- State transitions that violate rules silently fail (DeviceStateMachine.TransitionTo returns false)
- Fatal errors set device state to kDeviceStateFatalError, display error message, stop main loop
- HTTP failures (OTA, version check) caught with try-catch in Application event handler

## Cross-Cutting Concerns

**Logging:** ESP-IDF's esp_log.h with TAG-based filtering; logs prefixed with component name (e.g., "Application", "AudioService")

**Validation:** Protocol validates received JSON commands before execution; AudioService validates sample rates and frame durations before processing

**Authentication:** OTA activation uses challenge-response; MCP tools have permission checks (common vs user-only); network uses MQTT/WebSocket protocol-level auth

**Resource Management:** RAII in constructors/destructors (event groups, tasks, opus handles); cleanup in Application dtor; memory pooling for audio queues avoids fragmentation

---

*Architecture analysis: 2026-03-11*

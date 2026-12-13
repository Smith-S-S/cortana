# Codebase Structure

**Analysis Date:** 2026-03-11

## Directory Layout

```
xiaozhi-esp32/
├── main/                           # ESP32 firmware main component
│   ├── audio/                      # Audio capture, encoding, decoding, wake words
│   │   ├── codecs/                 # Hardware-specific audio codec implementations
│   │   ├── demuxer/                # OGG demuxer for audio streaming
│   │   ├── processors/             # Audio effects (AFE, VAD, debugging)
│   │   └── wake_words/             # Wake word detection models
│   ├── boards/                     # Hardware abstraction for 50+ board variants
│   │   ├── common/                 # Shared board code (board.h, wifi, buttons, LEDs)
│   │   ├── esp-box/                # Espressif ESP-Box specific implementation
│   │   ├── esp-box-3/              # ESP-Box 3 variant
│   │   ├── bread-compact-*/        # Bread Compact variants (WiFi, ML307, NT26)
│   │   ├── atoms3-echo-base/       # M5Stack Atoms3 Echo Base
│   │   └── [40+ other boards]      # Device-specific board implementations
│   ├── display/                    # Display rendering and UI
│   │   ├── lvgl_display/           # LVGL-based GUI framework
│   │   │   ├── gif/                # GIF animation support
│   │   │   └── jpg/                # JPEG image handling
│   │   ├── lcd_display.cc/h        # LCD display driver
│   │   ├── oled_display.cc/h       # OLED display driver
│   │   ├── emote_display.cc/h      # Emote/emoticon display mode
│   │   └── display.h               # Display base class
│   ├── led/                        # LED control
│   │   ├── circular_strip.cc/h     # LED ring/strip control
│   │   ├── gpio_led.cc/h           # GPIO-controlled LED
│   │   ├── single_led.cc/h         # Single LED control
│   │   └── led.h                   # LED base interface
│   ├── protocols/                  # Network communication protocols
│   │   ├── protocol.h              # Protocol base class and data structures
│   │   ├── mqtt_protocol.cc/h      # MQTT implementation
│   │   └── websocket_protocol.cc/h # WebSocket implementation
│   ├── assets/                     # Localized strings, images, emojis
│   │   ├── locales/                # Language translations (en-US, zh-CN, etc.)
│   │   ├── common/                 # Shared assets
│   │   └── lang_config.h           # Language configuration
│   ├── application.h/cc            # Main application orchestrator
│   ├── device_state_machine.h/cc   # State machine for device states
│   ├── device_state.h              # Device state enumeration
│   ├── audio_service.h/cc          # Audio I/O manager
│   ├── mcp_server.h/cc             # Model Context Protocol server
│   ├── ota.h/cc                    # Firmware OTA updates
│   ├── settings.h/cc               # Persistent settings storage
│   ├── system_info.h/cc            # Device system information
│   ├── main.cc                     # Entry point (app_main)
│   ├── CMakeLists.txt              # Firmware build configuration
│   ├── Kconfig.projbuild           # Firmware configuration options
│   └── idf_component.yml           # ESP-IDF component manifest
│
├── server/                         # Backend server components
│   ├── main/
│   │   ├── xiaozhi-server/         # Python FastAPI server
│   │   │   ├── core/               # Core backend logic
│   │   │   ├── config/             # Server configuration
│   │   │   ├── plugins_func/       # Plugin functions
│   │   │   ├── data/               # Data storage
│   │   │   ├── mysql/              # Database schemas
│   │   │   ├── app.py              # Flask/FastAPI entry point
│   │   │   ├── config.yaml         # Main configuration
│   │   │   └── docker-compose.yml  # Docker orchestration
│   │   ├── manager-api/            # Node.js REST API server
│   │   ├── manager-web/            # Web UI dashboard
│   │   └── manager-mobile/         # Mobile app (TypeScript/React)
│   │       ├── src/
│   │       │   ├── api/            # API clients and type definitions
│   │       │   ├── hooks/          # React hooks
│   │       │   ├── http/           # HTTP request utilities
│   │       │   ├── i18n/           # Internationalization
│   │       │   └── components/     # UI components
│   │       └── manifest.config.ts  # Mobile app configuration
│   └── docs/                       # Server documentation
│
├── docs/                           # Firmware documentation
├── scripts/                        # Build and utility scripts
├── partitions/                     # Partition tables for different boards
├── managed_components/             # ESP-IDF managed components cache
├── build/                          # CMake build output (generated)
├── DOC/                            # Additional documentation
└── .planning/                      # GSD planning artifacts
    └── codebase/                   # Architecture documentation
```

## Directory Purposes

**main/:**
- Purpose: ESP32 firmware main component; core device logic
- Contains: All C++ firmware source code, board definitions, audio processing, display drivers
- Key files: `application.cc` (main orchestrator), `audio_service.cc` (audio I/O), `device_state_machine.cc` (state control)

**main/boards/:**
- Purpose: Hardware abstraction layer for supporting 50+ different device variants
- Contains: Board-specific implementations (audio codec selection, GPIO setup, display type), shared utilities (WiFi, buttons, battery monitoring)
- Key files: `board.h` (abstract interface), `common/wifi_board.cc` (WiFi base class), device-specific files like `esp-box/esp-box.cc`
- Pattern: Each board in a subdirectory with its own `.cc` and `.h`; CMakeLists.txt selects the correct board at build time

**main/audio/:**
- Purpose: Audio input/output and codec management
- Contains: AudioService orchestrating three background tasks (input, output, codec), Opus encoder/decoder, audio processors (AFE for echo cancellation, VAD for voice detection), wake word detection
- Key files: `audio_service.h` (main interface), `audio_codec.h` (codec abstraction), `processors/` for audio effects, `wake_words/` for wake word engines
- Threading: 3 FreeRTOS tasks with queue-based communication between layers

**main/display/:**
- Purpose: Render UI to LCD, OLED, or emote-style displays
- Contains: Display implementations for multiple hardware types, LVGL integration for GUI, emoji rendering, theme system
- Key files: `display.h` (base class), `lcd_display.cc` (IPS/TFT LCDs), `lvgl_display/` (GUI framework), `emote_display.cc` (emoji/emoticon rendering)
- Threading: Lock guard ensures thread-safe access from multiple tasks

**main/led/:**
- Purpose: Control visual feedback LEDs (status indicators, breathing effects, custom animations)
- Contains: LED interface and implementations for different LED types
- Key files: `led.h` (base), `circular_strip.cc` (WS2812 LED rings), `gpio_led.cc` (GPIO-controlled LEDs)

**main/protocols/:**
- Purpose: Handle device-to-server communication (audio streaming, JSON commands)
- Contains: MQTT and WebSocket implementations of the Protocol interface
- Key files: `protocol.h` (base interface, binary protocol format definitions), `mqtt_protocol.cc` (MQTT implementation), `websocket_protocol.cc` (WebSocket implementation)

**main/assets/:**
- Purpose: Localized UI strings, emojis, and static assets
- Contains: Language translations (40+ languages in locales/), emoji definitions, common images
- Key files: `lang_config.h` (language selection), `locales/*/` directories (translation files), `assets.h/cc` (asset loading logic)

**server/main/xiaozhi-server/:**
- Purpose: Backend server handling device management, chat history, LLM integration
- Contains: Python FastAPI/Flask server, configuration, plugin system, database schemas
- Key files: `app.py` (entry point), `config.yaml` (main config), `core/` (business logic), `plugins_func/` (custom handlers)
- Data: YAML configuration files for LLM models, prompt templates, plugin definitions

**server/main/manager-mobile/:**
- Purpose: Mobile app for managing devices and interacting with server
- Contains: TypeScript/React mobile application, API clients, hooks, internationalization
- Key files: `src/api/` (API client definitions), `src/i18n/` (translations), `manifest.config.ts` (build config)

## Key File Locations

**Entry Points:**
- `main/main.cc`: ESP32 firmware entry point (app_main function)
- `server/main/xiaozhi-server/app.py`: Python backend server entry
- `server/main/manager-mobile/src/main.tsx`: Mobile app entry point

**Core Application Logic:**
- `main/application.h`: Application singleton class definition
- `main/application.cc`: Main event loop and initialization logic
- `main/device_state_machine.h`: State machine definition
- `main/audio/audio_service.h`: Audio I/O orchestration

**Configuration:**
- `main/Kconfig.projbuild`: Firmware build options (board selection, feature flags)
- `main/CMakeLists.txt`: Firmware build configuration
- `server/main/xiaozhi-server/config.yaml`: Server configuration (LLM, plugins, database)
- `server/main/manager-mobile/manifest.config.ts`: Mobile app build config

**Protocols & Communication:**
- `main/protocols/protocol.h`: Protocol interface and binary packet formats (BinaryProtocol2, BinaryProtocol3)
- `main/protocols/mqtt_protocol.cc`: MQTT implementation
- `main/protocols/websocket_protocol.cc`: WebSocket implementation
- `main/mcp_server.h`: Model Context Protocol (MCP) server for AI agent integration

**Hardware Abstraction:**
- `main/boards/common/board.h`: Board interface (factory pattern)
- `main/boards/common/wifi_board.cc`: WiFi connectivity base
- `main/audio/audio_codec.h`: Audio codec abstraction
- `main/display/display.h`: Display interface

## Naming Conventions

**Files:**
- C++ implementation: `.cc` (not `.cpp`)
- C++ headers: `.h` (not `.hpp`)
- C implementation: `.c`
- TypeScript: `.ts`
- Python: `.py`
- Class files match class name: `audio_service.h/cc` for `AudioService` class
- Test files: not detected (no test directory)

**Directories:**
- snake_case: `audio_service`, `display_test`
- Component grouping: audio/, display/, led/, protocols/, boards/
- Board-specific: `boards/{board-name}/` (hyphenated lowercase)
- Localization: `assets/locales/{lang-COUNTRY}/` (ISO 639-1 format)

**Classes:**
- PascalCase: `AudioService`, `DeviceStateMachine`, `LcdDisplay`
- Abstract base classes often prefixed: `Display`, `Protocol`, `Board`
- Implementations append specifics: `LcdDisplay`, `MqttProtocol`, `WifiBoard`

**Functions & Methods:**
- snake_case for free functions: `create_board()`, `app_main()`
- PascalCase for member methods: `GetInstance()`, `Initialize()`, `SetDeviceState()`
- Accessors: `Get` prefix for getters, `Set` prefix for setters
- Event handlers: `Handle` prefix (e.g., `HandleWakeWordDetectedEvent()`)
- Callbacks: `On` prefix (e.g., `OnIncomingAudio()`, `on_send_queue_available`)

**Variables:**
- snake_case: `audio_service_`, `event_group_`, `current_state_`
- Private members: `_` suffix: `audio_service_`, `event_group_`
- Constants: SCREAMING_SNAKE_CASE: `MAIN_EVENT_WAKE_WORD_DETECTED`, `TAG`
- Enum values: k prefix + PascalCase: `kDeviceStateListening`, `kAecOnDeviceSide`

## Where to Add New Code

**New Feature:**
- Primary code: `main/application.cc` (add event handler) + new module in appropriate `main/{subsystem}/`
- Tests: Not detected (no test directory exists)

**New Component/Module:**
- Implementation: `main/{subsystem}/new_feature.h/cc`
- Board integration: Update `main/boards/common/board.h` interface if hardware-dependent
- Configuration: Add Kconfig options in `main/Kconfig.projbuild` if user-selectable

**Utilities:**
- Shared helpers: `main/boards/common/` for cross-board utilities
- Protocol messages: `main/protocols/protocol.h` for new message types
- Audio processing: `main/audio/processors/` for new audio effects
- Display components: `main/display/lvgl_display/` for new UI elements

**New Board Support:**
- Create directory: `main/boards/{new-board-name}/`
- Implement: `{new-board-name}.h/cc` with Board subclass
- Register: Add CMakeLists.txt entry in `main/boards/` and update main `Kconfig.projbuild`
- Codecs: Reference existing codec in `main/audio/codecs/` or create new one

**Server Plugins:**
- Python server plugin: `server/main/xiaozhi-server/plugins_func/` - add Python module with handler functions
- Mobile API: `server/main/manager-mobile/src/api/` - add TypeScript API client
- Backend logic: `server/main/xiaozhi-server/core/` - add business logic module

## Special Directories

**build/:**
- Purpose: CMake build artifacts and generated files
- Generated: Yes (via `idf.py build`)
- Committed: No (in .gitignore)
- Contents: Compiled objects, intermediate files, final firmware binary

**managed_components/:**
- Purpose: ESP-IDF external component dependencies cache
- Generated: Yes (via `idf.py` with manifest requirements)
- Committed: No (in .gitignore)
- Contents: Third-party components (esp_audio_enc, esp_opus_enc, etc.)

**DOC/**
- Purpose: Generated or additional documentation artifacts
- Generated: Possibly (user-added docs)
- Committed: Yes (tracked in git)
- Contents: Markdown files, diagrams, guides

**.planning/codebase/**
- Purpose: GSD (Getting Stuff Done) codebase mapping artifacts
- Generated: No (manually created by tools)
- Committed: Yes (tracked in git)
- Contents: ARCHITECTURE.md, STRUCTURE.md, CONVENTIONS.md, TESTING.md, CONCERNS.md

---

*Structure analysis: 2026-03-11*

# Technology Stack

**Analysis Date:** 2026-03-11

## Languages

**Primary:**
- C++ (C++17) - Firmware for ESP32 devices
- Python 3.10+ - Backend server for AI voice assistant
- C - Low-level drivers and utilities
- CMake - Build system for firmware

**Secondary:**
- YAML - Configuration files
- JSON - Data serialization (cJSON library)

## Runtime

**Embedded Runtime:**
- ESP-IDF (Espressif IoT Development Framework) v5.5.3+
  - Target: ESP32, ESP32-S3, ESP32-C3, ESP32-C5, ESP32-C6, ESP32-P4
  - FreeRTOS kernel included in IDF

**Server Runtime:**
- Python 3.10 (recommended)
- asyncio for async programming
- Linux/macOS/Windows compatible

**Package Managers:**
- IDF Component Manager - Manages C++ components for firmware
- pip - Python package manager for server

## Frameworks

**Embedded Frameworks:**
- LVGL (Light and Versatile Graphics Library) v9.4.0 - UI rendering on LCD/OLED displays
- ESP-SR (Espressif Speech Recognition) v2.3.1 - Speech recognition models
- FreeRTOS - Real-time operating system
- mbed TLS - Cryptography (AES encryption for audio streams)

**Server Frameworks:**
- WebSocket Server - Real-time bidirectional communication with devices
- HTTP Server - REST endpoints for OTA updates and vision analysis
- asyncio - Async task scheduling and event handling

**Audio & Media:**
- OPUS codec - Audio compression for transmission
- OGG demuxer - Audio container support
- FFmpeg integration - Audio processing and codec support
- SileroVAD (Voice Activity Detection) - VAD filtering
- FunASR - Speech-to-text processing

**AI/ML Frameworks:**
- PyTorch 2.2.2 / TorchAudio 2.2.2 - Deep learning
- ModelScope - AI model registry and inference
- Sherpa-ONNX - Speech recognition models
- Edge-TTS (Microsoft) - Text-to-speech synthesis

**Display & UI:**
- LVGL 9.4.0 - UI framework for embedded displays
- FreeType 2.14.2 - Font rendering
- ESP-MMAP-Assets - Asset memory mapping for efficiency

**Hardware Drivers:**
- Led-Strip 3.0.3 - LED control
- Button library - Button input handling
- Knob - Rotary encoder support
- ADC Mic - Microphone input
- BMI270 Sensor - IMU support
- AXP2101 - Power management

**LCD/Display Drivers:**
- Multiple LCD controller support (ST7796, GC9A01, ILI9341, ST7701, ST7703, ST77916, SPD2010, CO5300, AXS15231B, NV3023, SH8601, JD9365, ILI9881C, EK79007)
- Touch controller support (FT5x06, GT911, GT1151, CST816S, CST9217, ST7123)

**ML307/NT26 Support:**
- ESP-ML307 v3.6.4 - 4G/5G modem support
- UART-ETH-Modem - Ethernet over UART
- UART-UHCI - UART Host Controller Interface

**Networking:**
- ESP-WiFi-Connect v3.1.1 - WiFi provisioning
- IOT-USBH-RNDIS - USB RNDIS for network connectivity
- IOT-ETH - Ethernet support
- lwIP - TCP/IP stack (part of IDF)

## Key Dependencies

**Critical (Embedded):**
- cJSON - JSON parsing for protocol messages
- MQTT - MQTT protocol implementation (libmqtt from Espressif)
- WebSocket library - WebSocket protocol support
- ESP-SR v2.3.1 - Speech recognition (Mandarin/English)
- LVGL 9.4.0 - Display rendering
- mbed TLS - TLS/SSL and AES encryption

**Critical (Server):**
- torch 2.2.2 / torchaudio 2.2.2 - PyTorch framework
- websockets 14.2 - WebSocket async protocol
- openai 2.8.1 - OpenAI API client
- google-generativeai 0.8.5 - Google Gemini API
- dashscope 1.25.2 - Alibaba Qwen LLM API
- funasr 1.2.7 - Speech recognition engine
- silero_vad 6.1.0 - Voice activity detection
- edge_tts 7.2.6 - Microsoft Edge TTS

**Audio Processing:**
- opuslib_next 1.1.5 - OPUS codec binding
- pydub 0.25.1 - Audio manipulation

**Infrastructure:**
- aiohttp 3.13.2 / aiohttp_cors 0.8.1 - HTTP async library with CORS
- httpx 0.28.1 - Async HTTP client
- ormsgpack 1.12.0 - MessagePack serialization
- ruamel.yaml 0.18.16 - YAML parsing
- loguru 0.7.3 - Structured logging
- requests 2.32.5 - Sync HTTP requests

**LLM & Memory:**
- cozepy 0.20.0 - Coze AI platform integration
- mem0ai 1.0.0 - Memory/context management
- powermem >= 0.3.1 - Extended memory support
- modelscope 1.32.0 - Model Hub integration

**MCP (Model Context Protocol):**
- mcp 1.22.0 - Model Context Protocol server implementation
- mcp-proxy 0.10.0 - MCP proxy

**Utilities:**
- PyJWT 2.10.1 - JWT authentication
- psutil 7.1.3 - System monitoring
- portalocker 3.2.0 - File locking
- Jinja2 3.1.6 - Template engine
- markitdown 0.1.3 - Markdown processing
- chardet 5.2.0 - Character encoding detection
- PySocks 1.7.1 - SOCKS proxy support
- aioconsole 0.8.2 - Async console input
- bs4 0.0.2 - BeautifulSoup (HTML parsing)
- cnlunar 0.2.0 - Chinese lunar calendar
- vosk 0.3.45 - Vosk speech recognition
- baidu-aip 4.16.13 - Baidu AI services
- numpy 1.26.4 - Numerical computing (PyTorch dependency)
- sherpa_onnx 1.12.17 - ONNX speech recognition

## Configuration

**Embedded Configuration:**
- `sdkconfig` - Main ESP-IDF configuration
- `sdkconfig.defaults` - Default settings for all targets
- `sdkconfig.defaults.{esp32,esp32c3,esp32s3,esp32c6,esp32p4}` - Target-specific defaults
- `idf_component.yml` - Component manifest with version constraints
- `partitions/v2/16m.csv` - Partition table definition

**Key Embedded Settings:**
- LVGL 9.2.2 configuration enabled (CONFIG_LV_*)
- MBEDTLS for secure connections
- CODEC_I2C_BACKWARD_COMPATIBLE disabled
- Bootloader app rollback enabled
- Custom partition table (16MB flash layout)
- OTA URL: configurable via sdkconfig (default: http://192.168.1.91:8003/xiaozhi/ota/)
- HTTPD max request header: 2048 bytes
- HTTPD max URI: 2048 bytes

**Server Configuration:**
- `config.yaml` - Main configuration file (located in `data/.config.yaml`)
- Settings loaded via `config/config_loader.py`
- Supports both local config and API-based config (read_config_from_api flag)
- HTTP port: configurable (default 8003)
- WebSocket port: configurable
- MQTT configuration: dynamically loaded from device activation
- Auth key: priority order = config.server.auth_key > manager-api.secret > auto-generated UUID

**Board Types Supported:**
60+ board variants configured including:
- Espressif dev boards (ESP-BOX, ESP-BOX-3, ESP-HI, ESP-Korvo2, etc.)
- M5Stack variants (Core S3, Core Tab5, Atom Echo, Cardputer, etc.)
- MagiClick variants (S3 2.4", 2.5", C3, C3 V2)
- Waveshare LCD/AMOLED/Touch boards (1.28" - 4.3")
- Bread Compact variants (WiFi, ML307, NT26, ESP32, LCD)
- Custom boards (EDA Pro, DF-K10, DF-S3-AI-CAM, etc.)

## Platform Requirements

**Development:**
- ESP-IDF 5.5.2+
- CMake 3.16+
- Python 3.10+ (recommended for server)
- FFmpeg (required by server for audio processing)

**Firmware Build Target:**
- ESP32 (baseline)
- ESP32-S3 (enhanced capabilities, camera, video)
- ESP32-C3 (compact, low power)
- ESP32-C5 (newer generation)
- ESP32-C6 (Thread/Matter support)
- ESP32-P4 (high performance, video)
- ESP32-H2 (BLE, Thread)

**Production Deployment:**
- HTTP/HTTPS endpoints for OTA and vision analysis
- WebSocket server for real-time audio/control
- MQTT broker access (for MQTT protocol backend)
- LLM API access (OpenAI, Google Gemini, Alibaba Dashscope, Baidu, etc.)
- Speech-to-text service (FunASR, Sherpa-ONNX, Baidu, Alibaba)
- Text-to-speech service (Edge-TTS, Alibaba Qwen, Baidu, etc.)

## Memory & Resource Constraints

**Embedded:**
- Main task stack: 8192 bytes (CONFIG_ESP_MAIN_TASK_STACK_SIZE)
- Watchdog timeout: 10 seconds
- PSRAM support enabled for larger models
- Dynamic memory allocation with mbed TLS

**Server:**
- Global garbage collection every 5 minutes
- Async task-based architecture for concurrent connections
- Connection pooling for API calls

---

*Stack analysis: 2026-03-11*

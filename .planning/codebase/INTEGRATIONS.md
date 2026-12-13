# External Integrations

**Analysis Date:** 2026-03-11

## APIs & External Services

**Large Language Models (LLM):**
- OpenAI (GPT-3.5, GPT-4)
  - SDK: `openai==2.8.1`
  - Auth: API key via config.yaml
  - Usage: Main conversation backbone
  - File: `server/main/xiaozhi-server/core/providers/llm/openai/openai.py`

- Google Gemini
  - SDK: `google-generativeai==0.8.5`
  - Auth: API key via config.yaml
  - File: `server/main/xiaozhi-server/core/providers/llm/gemini/gemini.py`

- Alibaba Qwen (Tongyi) via DashScope
  - SDK: `dashscope==1.25.2`
  - Auth: API key via config.yaml
  - File: `server/main/xiaozhi-server/core/providers/llm/AliBL/AliBL.py`

- Baidu Qianfan AI
  - SDK: `baidu-aip==4.16.13`
  - Auth: API key and secret via config.yaml
  - File: `server/main/xiaozhi-server/core/providers/llm/`

- Local/Ollama (OpenAI-compatible)
  - SDK: `openai==2.8.1` (compatibility mode)
  - Auth: Optional API key
  - File: `server/main/xiaozhi-server/core/providers/llm/ollama/ollama.py`

- Xinference (OpenAI-compatible)
  - SDK: `openai==2.8.1` (compatibility mode)
  - File: `server/main/xiaozhi-server/core/providers/llm/xinference/xinference.py`

**Speech-to-Text (ASR):**
- FunASR (Local/Cloud)
  - SDK: `funasr==1.2.7`
  - Supports real-time streaming transcription
  - File: `server/main/xiaozhi-server/core/providers/asr/`

- Sherpa-ONNX (Local)
  - SDK: `sherpa_onnx==1.12.17`
  - Offline speech recognition
  - File: `server/main/xiaozhi-server/core/providers/asr/`

- Alibaba Qwen3 ASR Flash
  - SDK: `dashscope==1.25.2`
  - Auth: API key via config.yaml
  - File: `server/main/xiaozhi-server/core/providers/asr/qwen3_asr_flash.py`

- Vosk (Local)
  - SDK: `vosk==0.3.45`
  - Offline speech recognition
  - File: `server/main/xiaozhi-server/core/providers/asr/`

- Baidu Speech
  - SDK: `baidu-aip==4.16.13`
  - Auth: API credentials
  - File: `server/main/xiaozhi-server/core/providers/asr/`

**Text-to-Speech (TTS):**
- Microsoft Edge TTS
  - SDK: `edge_tts==7.2.6`
  - No auth required (public API)
  - File: `server/main/xiaozhi-server/core/providers/tts/`

- Alibaba Qwen TTS
  - SDK: `dashscope==1.25.2`
  - Auth: API key via config.yaml
  - File: `server/main/xiaozhi-server/core/providers/tts/`

- Baidu TTS
  - SDK: `baidu-aip==4.16.13`
  - Auth: API credentials
  - File: `server/main/xiaozhi-server/core/providers/tts/`

- OpenAI TTS
  - SDK: `openai==2.8.1`
  - Auth: API key
  - File: `server/main/xiaozhi-server/core/providers/tts/`

**Voice Activity Detection (VAD):**
- Silero VAD
  - SDK: `silero_vad==6.1.0`
  - Local processing, no external API
  - File: `server/main/xiaozhi-server/core/providers/vad/`

**Memory/Context Management:**
- Mem0AI
  - SDK: `mem0ai==1.0.0`
  - Purpose: Long-term memory/context
  - File: `server/main/xiaozhi-server/core/providers/memory/`

- PowerMem
  - SDK: `powermem>=0.3.1`
  - Purpose: Extended memory with embedding support
  - Integrates with LLM and embedding providers
  - File: `server/main/xiaozhi-server/core/providers/memory/powermem/powermem.py`

**AI Platform Integration:**
- Coze Platform
  - SDK: `cozepy==0.20.0`
  - Purpose: Unified AI agent platform
  - Auth: API key and token
  - File: `server/main/xiaozhi-server/core/providers/llm/cozepy/`

**Model Hub:**
- ModelScope (Alibaba)
  - SDK: `modelscope==1.32.0`
  - Purpose: Model repository and inference
  - File: `server/main/xiaozhi-server/core/providers/`

**Vision/Image Analysis:**
- Google Gemini Vision
  - SDK: `google-generativeai==0.8.5`
  - Endpoint: `http://{server}:{port}/mcp/vision/explain`
  - File: `server/main/xiaozhi-server/core/api/vision_handler.py`
  - Auth: JWT token via `auth_key`

**Coze DashScope Streaming:**
- Alibaba DashScope WebSocket API
  - URL: `wss://dashscope.aliyuncs.com/api-ws/v1/inference`
  - File: `server/main/xiaozhi-server/core/providers/asr/aliyunbl_stream.py`

## Data Storage

**Databases:**
- NVS Flash (Non-Volatile Storage) - Embedded
  - Location: ESP-IDF managed
  - Usage: Device WiFi configuration, settings
  - File: `main/main.cc` (nvs_flash_init)

- File-based YAML Config
  - Location: `data/.config.yaml`
  - Type: Local YAML configuration file
  - Client: `ruamel.yaml==0.18.16`

**File Storage:**
- Local filesystem only
  - Partition table: `partitions/v2/16m.csv`
  - OTA firmware storage: Managed by ESP-IDF app_update component
  - Assets: ESP-MMAP-Assets for read-only embedded files

**Caching:**
- None configured for external services
- Local in-memory caching via Python dict/lru_cache

## Authentication & Identity

**Auth Provider:**
- Custom JWT-based authentication
  - Implementation: `core/auth.py`
  - Token generation: Auth key from config or auto-generated UUID
  - Locations used:
    - Vision analysis endpoint: `/mcp/vision/explain`
    - WebSocket connections
    - OTA token verification

**Device Authentication:**
- Serial number based identification
  - Obtained during activation
  - File: `main/system_info.cc` (GetSerialNumber)
  - Used for: Device registration, OTA updates

**Activation Flow:**
- Server generates activation challenge
- Device sends activation code
- Server verifies and provides:
  - MQTT server configuration (if applicable)
  - WebSocket server configuration (if applicable)
  - Server time synchronization

## Monitoring & Observability

**Error Tracking:**
- None - errors logged to console/files only

**Logs:**
- Server: Structured logging with loguru (loggers)
  - File: `server/main/xiaozhi-server/config/logger.py`
  - Format: JSON-compatible via loguru

- Embedded: ESP-LOG framework
  - File: `main/main.cc` and others use `esp_log.h`
  - Logging via `ESP_LOG*` macros (ESP_LOGW, ESP_LOGE, etc.)

**System Monitoring:**
- psutil 7.1.3 - System resource monitoring on server
- FreeRTOS stats - Embedded task statistics (CONFIG_FREERTOS_GENERATE_RUN_TIME_STATS)

## CI/CD & Deployment

**Hosting:**
- Local HTTP/WebSocket server (self-hosted)
  - File: `server/main/xiaozhi-server/core/http_server.py`
  - File: `server/main/xiaozhi-server/core/websocket_server.py`

**OTA Updates:**
- HTTP server endpoint: `http://{server}:{port}/xiaozhi/ota/`
- Configured URL in `sdkconfig.defaults`: `CONFIG_OTA_URL`
- Firmware download and verification via ESP-IDF
- Version check endpoint: Device -> Server GET request
- Rollback mechanism: Enabled via `CONFIG_BOOTLOADER_APP_ROLLBACK_ENABLE`

**CI Pipeline:**
- GitHub Actions
  - File: `.github/workflows/build.yml`
  - Purpose: Build firmware for supported targets

## Network Configuration

**Required Environment Variables:**
- MQTT:
  - `mqtt_host` - MQTT broker hostname
  - `mqtt_port` - MQTT broker port
  - `mqtt_username` - MQTT auth (optional)
  - `mqtt_password` - MQTT auth (optional)

- WebSocket:
  - `websocket_host` - WebSocket server hostname
  - `websocket_port` - WebSocket server port

- HTTP Server:
  - `http_port` - HTTP server port (default: 8003)

- LLM Providers:
  - OpenAI: `openai_api_key`, `openai_base_url` (optional)
  - Gemini: `gemini_api_key`
  - Alibaba: `dashscope_api_key`, `dashscope_base_url` (optional)
  - Baidu: `baidu_api_key`, `baidu_secret_key`

- Speech Services:
  - FunASR: Model configuration
  - Sherpa-ONNX: Model path
  - Baidu: `baidu_api_key`, `baidu_secret_key`

- Manager API (Optional):
  - `manager-api.secret` - Secret key for authentication
  - `manager-api.base_url` - Management API endpoint

**Secrets Location:**
- Server: `config.yaml` file (should be kept secure)
- Embedded: NVS Flash or OTA downloaded configuration

## Protocols & Connectivity

**Device -> Server Communication:**

**Protocol Option 1: MQTT + UDP for Audio**
- Main control: MQTT (Espressif MQTT client)
  - QoS: Configurable
  - Topics: Device publishes to configurable publish_topic
  - Payload encryption: Optional AES-128 encryption
  - File: `main/protocols/mqtt_protocol.h`, `main/protocols/mqtt_protocol.cc`

- Audio streaming: UDP for low latency
  - Packet structure: Custom binary protocol with AES encryption
  - File: `main/protocols/mqtt_protocol.cc` (UDP handler)
  - Encryption: AES-128 (key and nonce negotiated via MQTT)

**Protocol Option 2: WebSocket**
- Unified transport for control and audio
- Binary frames for audio (OPUS codec)
- JSON frames for control messages
- File: `main/protocols/websocket_protocol.h`, `main/protocols/websocket_protocol.cc`
- Server support: `server/main/xiaozhi-server/core/websocket_server.py`

**Binary Protocol Versions:**
- Protocol v2: 16-byte header + payload
  - Fields: version, type (OPUS/JSON), reserved, timestamp, payload_size
  - File: `main/protocols/protocol.h` (BinaryProtocol2)

- Protocol v3: 4-byte header + payload
  - Fields: type, reserved, payload_size
  - File: `main/protocols/protocol.h` (BinaryProtocol3)

**Event-Based Communication:**
- Wake word detection message format
- Start/stop listening commands
- Abort speaking signal
- State change notifications

## Webhooks & Callbacks

**Incoming Webhooks:**
- Vision analysis: POST `/mcp/vision/explain`
  - Request: Image + query
  - Response: Analysis result
  - Auth: JWT token required
  - File: `server/main/xiaozhi-server/core/api/vision_handler.py`

- OTA version check: POST `{ota_url}/check`
  - Request: Device info + version
  - Response: New firmware URL (if available)
  - File: `server/main/xiaozhi-server/core/api/ota_handler.py`

**Outgoing Webhooks:**
- None implemented

**MCP (Model Context Protocol):**
- Server: `mcp==1.22.0`
- Proxy: `mcp-proxy==0.10.0`
- MCP endpoint: Configurable via `mcp_endpoint` config
- Call endpoint: Converted to `/call/` prefix for MCP integration
- File: `server/main/xiaozhi-server/core/handle/`

## Device Configuration Exchange

**Activation Payload:**
- Device sends: Device type, serial number, current version, activation code
- Server responds (JSON):
  - `mqtt_config`: MQTT broker hostname/port/credentials
  - `websocket_config`: WebSocket server endpoint
  - `server_time`: Server-side time for clock sync
  - `activation_message`: Custom message to display
  - File: `main/ota.cc` (Ota::Activate)

**OTA Update Flow:**
1. Device checks: GET `/xiaozhi/ota/` with device info
2. Server responds: Firmware URL + metadata
3. Device downloads: HTTP GET to firmware URL
4. Device verifies: SHA256 signature check
5. Device applies: Rollback enabled for recovery
6. Device reports: Update status back to server
- File: `main/ota.cc` (Ota::CheckVersion, Ota::Upgrade)

---

*Integration audit: 2026-03-11*

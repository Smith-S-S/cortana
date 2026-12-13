# Cortana ESP32 + OpenClaw - Complete Project Pipeline

## Project Overview

This project connects a **Spotpear ESP32-S3 1.28" LCD Box** to an **OpenClaw AI brain** (Gemini LLM) running on a VPS, using **xiaozhi-server** as middleware. The result is a physical voice assistant ("Cortana") — press a button, speak, and hear an AI response through the speaker.

### Core Value

> Speak to the ESP32 and get an intelligent voice response from the same AI brain that handles Telegram — a unified AI assistant accessible from both physical hardware and messaging.

### Architecture Diagram

```mermaid
graph TB
    subgraph ESP32["ESP32-S3 (Spotpear 1.28in Box)"]
        MIC[Microphone] --> OPUS_ENC[Opus Encoder]
        BTN[Push Button] --> APP[Application Layer]
        APP --> OPUS_ENC
        OPUS_DEC[Opus Decoder] --> SPEAKER[ES8311 Speaker]
        LCD[GC9A01 Round LCD]
        TOUCH[CST816D Touch]
    end

    subgraph NETWORK["Network Layer"]
        WIFI[WiFi Router]
        TS_FUNNEL[Tailscale Funnel<br/><TAILSCALE_FUNNEL_HOST>]
    end

    subgraph VPS["VPS (Hostinger - <VPS_PUBLIC_IP>)"]
        subgraph TAILSCALE["Tailscale (<VPS_TAILSCALE_IP>)"]
            direction TB
            XIAOZHI[xiaozhi-server<br/>Port 8000 WS / 8003 HTTP]
            OTA[OTA Handler<br/>Port 8003]
        end

        subgraph PIPELINE["Voice Pipeline"]
            VAD[SileroVAD<br/>Voice Activity Detection]
            ASR[Groq ASR<br/>whisper-large-v3-turbo]
            LLM[OpenClaw Proxy<br/>Port 18789]
            GEMINI[Gemini 3 Flash<br/>Google Cloud]
            TTS[EdgeTTS<br/>en-US-AvaNeural]
        end

        TELEGRAM[Telegram Bot]
    end

    OPUS_ENC -->|"wss:// Opus packets"| WIFI
    WIFI --> TS_FUNNEL
    TS_FUNNEL -->|"TLS terminated<br/>proxy to localhost:8000"| XIAOZHI
    XIAOZHI --> VAD
    VAD -->|"Speech detected"| ASR
    ASR -->|"Text"| LLM
    LLM --> GEMINI
    GEMINI -->|"Response text"| TTS
    TTS -->|"Opus audio stream"| XIAOZHI
    XIAOZHI -->|"wss://"| TS_FUNNEL
    TS_FUNNEL --> WIFI
    WIFI --> OPUS_DEC

    ESP32 -->|"Boot: OTA query"| OTA
    OTA -->|"WebSocket URL"| ESP32

    TELEGRAM -->|"Same OpenClaw brain"| LLM

    style ESP32 fill:#1a1a2e,stroke:#e94560,color:#fff
    style VPS fill:#0f3460,stroke:#16213e,color:#fff
    style PIPELINE fill:#533483,stroke:#16213e,color:#fff
```

---

## How It Works (Step by Step)

### 1. Boot Sequence

1. ESP32 powers on, initializes hardware (I2C bus, ES8311 codec, ADC, buttons, LED)
2. Attempts WiFi connection using stored credentials
3. If no WiFi credentials → enters **SoftAP config mode** (BOOT button)
4. Once connected to WiFi, queries the **OTA endpoint** to get the WebSocket URL
5. OTA response contains the WebSocket address: `wss://<TAILSCALE_FUNNEL_HOST>/xiaozhi/v1/`
6. ESP32 establishes WebSocket connection to the server
7. Server sends a **hello message** with `audio_params` (Opus format, 24kHz, 60ms frames)
8. Device enters idle state — LCD shows idle screen, ready for input

### 2. Voice Interaction Flow

1. User **presses and holds** the KEY button (push-to-talk)
2. `Application::StartListening()` activates the microphone
3. Audio captured at 16kHz, encoded to **Opus** format
4. Opus packets streamed over **WebSocket** to server
5. **SileroVAD** detects speech boundaries (voice activity detection)
6. When speech ends, audio is sent to **Groq ASR** (whisper-large-v3-turbo) for transcription
7. Transcribed text sent to **OpenClaw** proxy (port 18789) which forwards to **Gemini 3 Flash**
8. AI response text sent to **EdgeTTS** (Microsoft, en-US-AvaNeural voice)
9. TTS audio encoded to Opus and streamed back to ESP32
10. ESP32 decodes Opus and plays through **ES8311** speaker
11. User **releases** button → `Application::StopListening()`

### 3. Server Persona

The server is configured with a **Cortana English prompt** (1-3 sentences for speech responses), replacing the default Chinese xiaozhi persona.

---

## Technical Implementation

### ESP32 Setup (For a New Device)

#### Prerequisites
- **ESP-IDF v5.5.3+** installed
- **PowerShell** (not Git Bash — `MSYSTEM` env var causes idf.py to abort)
- ESP32-S3 board connected via USB (note your COM port)

#### Step 1: Clone and Configure

```powershell
git clone <this-repo>
cd xiaozhi-esp32
```

#### Step 2: Set Board Target

```powershell
idf.py set-target esp32s3
```

#### Step 3: Configure via Menuconfig

```powershell
idf.py menuconfig
```

Navigate to:
- **Xiaozhi Assistant Configuration** → **OTA URL**: Set to your server's OTA endpoint
  - Current: `https://<TAILSCALE_FUNNEL_HOST>/xiaozhi/ota/`
- **Board Selection** → Select `esp-spot` (or your board type)

The OTA URL is already set in `sdkconfig.defaults` line 79:
```
CONFIG_OTA_URL="https://<TAILSCALE_FUNNEL_HOST>/xiaozhi/ota/"
```

#### Step 4: Build

```powershell
idf.py build
```

Output: `build/xiaozhi.bin` (~2.8MB) + bootloader, partition table, OTA data

#### Step 5: Flash

```powershell
idf.py -p COM7 flash
```

Flashes 5 partitions: bootloader, partition table, OTA data, application, storage.

#### Step 6: Monitor

```powershell
idf.py -p COM7 monitor
```

#### Step 7: WiFi Provisioning

On first boot (no stored WiFi):
1. ESP32 enters **SoftAP mode** automatically
2. Connect your phone to the ESP32's WiFi hotspot
3. Open the captive portal and enter your WiFi SSID + password
4. ESP32 stores credentials in NVS flash and reboots
5. **Alternative**: Press the **BOOT button** at any time to re-enter WiFi config mode

---

### VPS Deployment (What's on the Server)

**Host:** Hostinger VPS at `<VPS_PUBLIC_IP>` (Tailscale IP: `<VPS_TAILSCALE_IP>`)

#### Installed Components

| Component | Location | Purpose |
|-----------|----------|---------|
| xiaozhi-server | `~/xiaozhi-server/` | WebSocket middleware, handles ESP32 connections |
| OpenClaw v2026.3.8 | Running on VPS | LLM proxy to Gemini, chat completions API |
| Tailscale | System service | Secure networking + Funnel for public access |
| Python venv | `~/xiaozhi-server/venv/` | Server runtime environment |
| Silero VAD model | `~/xiaozhi-server/models/snakers4_silero-vad/` | ONNX voice activity detection |
| Telegram Bot | Running on VPS | Connected to same OpenClaw brain |

#### Server Configuration

The server uses two config files:
- **`config.yaml`** (default, read-only): Base configuration with all provider options
- **`data/.config.yaml`** (overrides): Your actual configuration — keys, URLs, module selections

Key settings in `data/.config.yaml`:

```yaml
server:
  ip: 0.0.0.0
  port: 8000          # WebSocket
  http_port: 8003     # OTA + HTTP API
  websocket: wss://<TAILSCALE_FUNNEL_HOST>/xiaozhi/v1/

selected_module:
  VAD: SileroVAD       # Voice activity detection (ONNX, no PyTorch needed)
  ASR: GroqASR         # Cloud speech recognition (Groq free tier)
  LLM: OpenClawLLM     # Proxy to Gemini via localhost:18789
  TTS: EdgeTTS         # Microsoft cloud TTS (free)
  Memory: nomem        # No conversation memory
  Intent: function_call

VAD:
  SileroVAD:
    type: silero                          # MUST match filename silero.py
    model_dir: models/snakers4_silero-vad

ASR:
  GroqASR:
    type: openai
    api_key: <your-groq-api-key>
    base_url: https://api.groq.com/openai/v1/audio/transcriptions
    model_name: whisper-large-v3-turbo

LLM:
  OpenClawLLM:
    type: openai
    base_url: http://localhost:18789/v1
    api_key: <your-openclaw-bearer-token>
    model_name: gemini-3-flash

TTS:
  EdgeTTS:
    type: edge
    voice: en-US-AvaNeural    # English voice for Cortana persona
```

#### Starting the Server

```bash
# SSH into VPS
ssh user@<VPS_PUBLIC_IP>

# Activate venv and start
cd ~/xiaozhi-server
source venv/bin/activate
nohup python app.py > tmp/logs/server.log 2>&1 &

# Check it's running
ps aux | grep app.py
tail -f tmp/logs/server.log
```

#### Stopping the Server

```bash
# Find and kill the process
ps aux | grep app.py
kill <PID>
# IMPORTANT: Always kill ALL old processes before restarting
```

---

### Networking & Connectivity

#### Why Tailscale Funnel?

The Hostinger VPS has a **provider-level firewall** that blocks external inbound traffic on non-standard ports (like 8003 and 8000). Direct access via `http://<VPS_PUBLIC_IP>:8003` does NOT work from the internet.

**Solution: Tailscale Funnel** — exposes local ports via Tailscale's network as HTTPS endpoints.

#### Tailscale Configuration

```bash
# On VPS — install and authenticate Tailscale
curl -fsSL https://tailscale.com/install.sh | sh
sudo tailscale up

# Enable Funnel to expose ports publicly
sudo tailscale funnel --bg 8003  # OTA endpoint (HTTPS)
sudo tailscale funnel --bg 8000  # WebSocket endpoint (HTTPS/WSS)
```

#### Ports in Use

| Port | Protocol | Exposed Via | Purpose |
|------|----------|-------------|---------|
| 8000 | WebSocket | `wss://<TAILSCALE_FUNNEL_HOST>:8000/xiaozhi/v1/` | ESP32 ↔ Server real-time audio |
| 8003 | HTTP | `https://<TAILSCALE_FUNNEL_HOST>/xiaozhi/ota/` | OTA endpoint (device discovery) |
| 18789 | HTTP | localhost only | OpenClaw LLM proxy (Gemini) |
| 443 | HTTPS | Tailscale Funnel default | TLS termination point |

#### Connection Flow

```
ESP32 → WiFi Router → Internet → Tailscale Funnel (<TAILSCALE_FUNNEL_HOST>)
                                        ↓ TLS terminated
                                  localhost:8000 (xiaozhi-server WebSocket)
                                  localhost:8003 (xiaozhi-server HTTP/OTA)
```

Tailscale Funnel terminates TLS before proxying to localhost — the server itself listens on plain HTTP/WS internally.

#### OpenClaw Integration

OpenClaw runs as an LLM proxy on the VPS:
- Listens on `localhost:18789`
- Provides OpenAI-compatible chat completions API
- Forwards requests to **Gemini 3 Flash** (Google Cloud)
- Requires **Bearer token authentication** — requests without `Authorization` header return 401
- Same instance serves both the ESP32 (via xiaozhi-server) and the Telegram bot

---

### API Keys & Secrets

| Service | Where Configured | Purpose |
|---------|-----------------|---------|
| Groq API Key | `data/.config.yaml` → ASR.GroqASR.api_key | Speech-to-text (free tier) |
| OpenClaw Bearer Token | `data/.config.yaml` → LLM.OpenClawLLM.api_key | Auth for Gemini proxy |
| Gemini API Key | OpenClaw config (separate) | Google Gemini LLM access |
| EdgeTTS | No key needed | Microsoft TTS (free, no auth) |
| Tailscale | System service auth | Network tunneling |
| Telegram Bot Token | Telegram bot config (separate) | Bot API access |

---

## Commands Reference

### ESP32 (PowerShell — NOT Git Bash)

```powershell
# Build
idf.py build

# Flash
idf.py -p COM7 flash

# Monitor serial output
idf.py -p COM7 monitor

# Full build + flash + monitor
idf.py -p COM7 flash monitor

# Menuconfig (change board, OTA URL, etc.)
idf.py menuconfig

# Clean build
idf.py fullclean
idf.py build
```

### VPS Server

```bash
# Start server
cd ~/xiaozhi-server && source venv/bin/activate
nohup python app.py > tmp/logs/server.log 2>&1 &

# Stop server
kill $(pgrep -f "python app.py")

# View logs
tail -f ~/xiaozhi-server/tmp/logs/server.log

# Check Tailscale status
tailscale status
tailscale funnel status

# Restart Tailscale Funnel
sudo tailscale funnel --bg 8003
sudo tailscale funnel --bg 8000
```

---

## Problems Encountered & Solutions

### 1. ESP-IDF Won't Run in Git Bash
**Problem:** `idf.py` aborts immediately with `MSYSTEM` environment variable error.
**Solution:** Always use **PowerShell** with `MSYSTEM` unset. Never use Git Bash for ESP-IDF commands.

### 2. Hostinger Firewall Blocks Ports 8000/8003
**Problem:** Direct VPS IP `<VPS_PUBLIC_IP>:8003` unreachable from internet — Hostinger blocks non-standard inbound ports.
**Solution:** Deployed **Tailscale Funnel** to expose services via `<TAILSCALE_FUNNEL_HOST>` (HTTPS). Updated OTA URL and WebSocket URL to use Tailscale endpoints.

### 3. WebSocket Immediate Disconnect (Error 1011)
**Problem:** ESP32 connects to WebSocket, server immediately closes with internal error 1011.
**Root Cause:** Server's `config.yaml` was missing critical top-level keys: `xiaozhi` (hello message with `audio_params`), `exit_commands`, `wakeup_words`, `enable_wakeup_words_response_cache`, `close_connection_no_voice_time`. The `ConnectionHandler.__init__` crashed on `KeyError`.
**Solution:** Added ALL required upstream config sections to `config.yaml`.

### 4. ESP32 Stuck on "Listening" — No Speech Detection
**Problem:** ESP32 sends audio, server receives Opus packets, but never triggers speech recognition. Device stays stuck on "listening" forever.
**Root Cause:** `selected_module` in config was missing `VAD: SileroVAD`. Without VAD, audio is received but speech boundaries are never detected, so ASR never triggers.
**Solution:** Added `VAD: SileroVAD` to `selected_module` and configured the VAD section with `type: silero` (matching the filename `silero.py`, NOT the class name `SileroVAD`).

### 5. Server Crash — "SileroVAD" Not Recognized
**Problem:** Server crashes on startup with VAD type not recognized.
**Root Cause:** VAD config was using the class name `SileroVAD` instead of the module filename `silero`. The factory function resolves by filename.
**Solution:** Set VAD config to `type: silero` with `model_dir: models/snakers4_silero-vad`.

### 6. Old Server Process Still Running
**Problem:** After killing the server, a new `python app.py` fails to bind port or behaves strangely.
**Solution:** Always `kill ALL old server processes` before restarting: `kill $(pgrep -f "python app.py")`.

### 7. Missing Python Packages
**Problem:** Server fails to start due to missing packages.
**Solution:** Added 5 missing packages to `requirements-slim.txt`: `cryptography`, `mcp`, `bs4`, `markitdown`, `cnlunar`.

---

## Giving This to Someone Else (WiFi Change / New Setup)

### What Happens When WiFi Changes

The ESP32 stores WiFi credentials in **NVS (Non-Volatile Storage)** flash. When you move the device to a new WiFi network:

1. **Power on the ESP32** — it will try to connect to the old WiFi
2. **It will fail** and eventually time out
3. **Press the BOOT button** — this triggers `EnterWifiConfigMode()`
4. The ESP32 starts a **SoftAP hotspot** (creates its own WiFi network)
5. Connect your phone/laptop to the ESP32's hotspot
6. A captive portal opens — enter the new WiFi SSID and password
7. ESP32 stores the new credentials and reboots
8. It connects to the new WiFi and resumes normal operation

**No reflashing needed** — WiFi credentials are stored separately from the firmware.

### Full Setup Checklist for a New User

#### A. Server Side (VPS or any Linux machine)

1. **Clone xiaozhi-server** and set up Python venv
2. **Install dependencies**: `pip install -r requirements-slim.txt`
3. **Create `data/.config.yaml`** with your API keys:
   - Get a **Groq API key** (free): https://console.groq.com/keys
   - Set up **OpenClaw** or any OpenAI-compatible LLM proxy
   - EdgeTTS needs no key
4. **Critical config keys that MUST exist** in `config.yaml`:
   - `xiaozhi` section (hello message with `audio_params`)
   - `exit_commands`
   - `wakeup_words`
   - `enable_wakeup_words_response_cache`
   - `close_connection_no_voice_time`
   - `selected_module` with `VAD: SileroVAD`
5. **Set up Tailscale Funnel** (or ensure ports 8000/8003 are publicly accessible)
6. **Start the server**: `python app.py`

#### B. ESP32 Side

1. **Install ESP-IDF v5.5.3+**
2. **Clone this repo**
3. **Edit `sdkconfig.defaults`** line 79 — change `CONFIG_OTA_URL` to your server's OTA endpoint
4. **Build**: `idf.py set-target esp32s3 && idf.py build`
5. **Flash**: `idf.py -p <YOUR_COM_PORT> flash`
6. **WiFi setup**: BOOT button → SoftAP → enter WiFi credentials
7. **Verify**: Monitor serial output — should show WiFi connected, OTA query successful, idle state

#### C. What They Need to Change

| Item | Where | What to Change |
|------|-------|---------------|
| WiFi | BOOT button on ESP32 | New SSID + password via SoftAP |
| OTA URL | `sdkconfig.defaults` line 79 | Their server's OTA endpoint |
| Server URL | `data/.config.yaml` → server.websocket | Their server's WebSocket URL |
| Groq API Key | `data/.config.yaml` → ASR section | Their own Groq key |
| LLM Backend | `data/.config.yaml` → LLM section | Their LLM proxy or direct API |
| AI Persona | `data/.config.yaml` → prompt | Custom system prompt |
| TTS Voice | `data/.config.yaml` → TTS section | EdgeTTS voice name |

---

## Project Roadmap & Progress

| Phase | Description | Status | Completed |
|-------|-------------|--------|-----------|
| 1. Server Pipeline | VPS server with ASR → LLM → TTS pipeline | Complete | 2026-03-11 |
| 2. ESP32 Connection | Firmware configured, flashed, connected via WebSocket | Complete | 2026-03-12 |
| 3. Voice Round-Trip | End-to-end voice conversation working | Complete | 2026-03-13 |
| 4. Telegram Mirroring | Telegram messages spoken on ESP32 | Not Started | — |

### Voice Pipeline (Confirmed Working)

```
ESP32 button press
    → Mic capture (16kHz)
    → Opus encode
    → WebSocket (wss:// via Tailscale Funnel port 8443)
    → SileroVAD (speech boundary detection)
    → Groq ASR (whisper-large-v3-turbo)
    → OpenClaw/Gemini LLM
    → EdgeTTS (en-US-AvaNeural)
    → Opus stream back
    → ESP32 speaker playback
```

---

## Key Files Reference

| File | Purpose |
|------|---------|
| `sdkconfig.defaults` | ESP-IDF build defaults including OTA URL |
| `main/Kconfig.projbuild` | Menuconfig options for OTA URL |
| `main/boards/esp-spot/esp_spot_board.cc` | Board hardware driver (I2C, buttons, codec, LED) |
| `main/application.{h,cc}` | Main app logic — StartListening/StopListening |
| `main/protocols/websocket_protocol.{h,cc}` | WebSocket connection and hello handshake |
| `main/protocols/protocol.h` | Protocol interface — listening modes |
| `main/boards/common/wifi_board.{h,cc}` | WiFi management and SoftAP provisioning |
| `server/main/xiaozhi-server/app.py` | Server entry point |
| `server/main/xiaozhi-server/config.yaml` | Default server configuration |
| `server/main/xiaozhi-server/core/api/ota_handler.py` | OTA endpoint that returns WebSocket URL |
| `server/main/xiaozhi-server/core/providers/vad/silero.py` | Silero VAD implementation |
| `server/main/xiaozhi-server/core/providers/asr/openai.py` | Groq/OpenAI ASR provider |
| `server/main/xiaozhi-server/core/providers/tts/edge.py` | EdgeTTS provider |

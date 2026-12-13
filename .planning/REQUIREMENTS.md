# Requirements: Cortana ESP32 + OpenClaw Integration

**Defined:** 2026-03-11
**Core Value:** Speak to the ESP32 and get an intelligent voice response from the same AI brain that handles Telegram

## v1 Requirements

Requirements for initial release. Each maps to roadmap phases.

### Server Setup

- [x] **SERV-01**: VPS xiaozhi-server starts successfully with activated config (.config.yaml from .config.vps.yaml)
- [x] **SERV-02**: Groq ASR pipeline transcribes audio input to text correctly
- [x] **SERV-03**: OpenClaw LLM processes text queries and returns intelligent responses via chat completions API
- [x] **SERV-04**: EdgeTTS converts response text to streamable audio

### ESP32 Configuration

- [x] **ESP-01**: ESP32 firmware configured with VPS OTA URL (http://<VPS_PUBLIC_IP>:8003/xiaozhi/ota/)
- [x] **ESP-02**: Firmware builds successfully for sp-esp32-s3-1.28-box board target
- [x] **ESP-03**: ESP32 flashed to COM7, connects to WiFi, and discovers WebSocket endpoint via OTA

### Voice Integration

- [x] **VOIC-01**: User speaks to ESP32 and Opus-encoded audio streams to VPS via WebSocket
- [x] **VOIC-02**: VPS processes speech through full pipeline (Groq ASR → OpenClaw/Gemini LLM → EdgeTTS)
- [x] **VOIC-03**: ESP32 receives and plays back AI voice response through ES8311 speaker

### Function Calls & MCP Tools

- [x] **FUNC-01**: Server Intent module configured for `function_call` mode, LLM receives ESP32 MCP tools via auto-discovery
- [x] **FUNC-02**: Voice command "set volume to X" triggers `self.audio_speaker.set_volume` and ESP32 volume changes
- [x] **FUNC-03**: Voice command "what's the current volume?" triggers `self.get_device_status` and LLM reports status
- [x] **FUNC-04**: LLM model reliably generates well-formed function calls (model validated or swapped for function-calling support)

### Telegram Mirroring

- [ ] **TELE-01**: Telegram conversation messages forwarded to ESP32 via xiaozhi-server
- [ ] **TELE-02**: Non-conversational content (code blocks, images, commands) filtered out before forwarding
- [ ] **TELE-03**: ESP32 speaks mirrored Telegram messages via TTS through speaker

## v2 Requirements

Deferred to future release. Tracked but not in current roadmap.

### Wake Word

- **WAKE-01**: ESP32 activates on voice wake word without button press
- **WAKE-02**: Custom wake word training and configuration

### Multi-Device

- **MULT-01**: Multiple ESP32 devices connected to same OpenClaw brain
- **MULT-02**: Device-specific routing of Telegram messages

### Advanced Telegram

- **ADVT-01**: ESP32 voice messages sent back to Telegram as text
- **ADVT-02**: Bidirectional Telegram-ESP32 conversation routing

## Out of Scope

| Feature | Reason |
|---------|--------|
| Local ASR/TTS on VPS | Slim server build has no PyTorch, using cloud APIs |
| Camera/vision features | Voice-only integration for v1 |
| MQTT protocol | WebSocket is simpler and already implemented |
| Custom TTS voice | EdgeTTS en-US-AvaNeural is sufficient for v1 |
| Docker deployment | Running directly in Python venv on VPS |

## Traceability

Which phases cover which requirements. Updated during roadmap creation.

| Requirement | Phase | Status |
|-------------|-------|--------|
| SERV-01 | Phase 1 | Complete |
| SERV-02 | Phase 1 | Complete |
| SERV-03 | Phase 1 | Complete |
| SERV-04 | Phase 1 | Complete |
| ESP-01 | Phase 2 | Complete |
| ESP-02 | Phase 2 | Complete |
| ESP-03 | Phase 2 | Complete |
| VOIC-01 | Phase 3 | Complete |
| VOIC-02 | Phase 3 | Complete |
| VOIC-03 | Phase 3 | Complete |
| FUNC-01 | Phase 4 | Complete |
| FUNC-02 | Phase 4 | Complete |
| FUNC-03 | Phase 4 | Complete |
| FUNC-04 | Phase 4 | Complete |
| TELE-01 | Phase 5 | Pending |
| TELE-02 | Phase 5 | Pending |
| TELE-03 | Phase 5 | Pending |

**Coverage:**
- v1 requirements: 17 total
- Mapped to phases: 17
- Unmapped: 0

---
*Requirements defined: 2026-03-11*
*Last updated: 2026-03-14 after 04-01 execution — FUNC-01, FUNC-04 complete*

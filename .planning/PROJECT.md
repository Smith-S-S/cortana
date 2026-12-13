# Cortana ESP32 + OpenClaw Integration

## What This Is

An integration project connecting an ESP32-S3 1.28" LCD Box (Spotpear) to an OpenClaw AI brain running Gemini on a VPS, with a lightweight xiaozhi-server as middleware. The system enables bidirectional voice interaction through the ESP32 and text interaction through Telegram, both powered by the same AI backend. Conversation messages from Telegram are mirrored to the ESP32 as speech (excluding code blocks and non-conversational content).

## Core Value

Speak to the ESP32 and get an intelligent voice response from the same AI brain that handles Telegram — a unified AI assistant accessible from both physical hardware and messaging.

## Requirements

### Validated

- WiFi-connected ESP32-S3 firmware with audio I/O (ES8311 codec) — existing xiaozhi-esp32
- Touch and button interaction for toggling voice chat — existing board code
- WebSocket protocol for streaming audio to/from server — existing protocol layer
- OTA-based server discovery (ESP32 gets WebSocket URL from OTA endpoint) — existing
- Opus audio encoding/decoding for efficient streaming — existing
- LCD display with status bar and chat messages — existing
- Power management and sleep modes — existing
- Telegram bot connected to OpenClaw with Gemini LLM — existing on VPS

### Active

- [ ] VPS xiaozhi-server running with Groq ASR + OpenClaw LLM + EdgeTTS pipeline
- [ ] ESP32 configured and flashed to connect to VPS WebSocket endpoint
- [ ] End-to-end voice round-trip: speak → ASR → LLM → TTS → voice response
- [ ] Telegram messages mirrored to ESP32 as speech (conversation only, no code blocks)
- [ ] ESP32 voice messages processed by same OpenClaw brain as Telegram

### Out of Scope

- Custom wake word training — using button/touch activation for v1
- Video/camera features — voice-only integration
- Multiple ESP32 devices — single device for now
- Custom TTS voices — using EdgeTTS default (en-US-AvaNeural)
- MQTT protocol — using WebSocket only

## Context

**Infrastructure (VPS - <VPS_PUBLIC_IP>):**
- OpenClaw v2026.3.8 running with Gemini 3 Flash, chat completions on port 18789
- Slim xiaozhi-server (~1.17GB) with all files uploaded, Python venv ready
- `.config.vps.yaml` exists but needs activation as `.config.yaml`
- Telegram bot already connected to OpenClaw

**ESP32 Hardware:**
- Board: Spotpear ESP32-S3 1.28" Box (GC9A01 round LCD, CST816D touch, ES8311 audio)
- Connected on COM7
- Firmware: xiaozhi-esp32 (C++17, ESP-IDF v5.5.3+)
- Needs OTA URL pointed to VPS (http://<VPS_PUBLIC_IP>:8003/xiaozhi/ota/)

**Server Pipeline:**
- ASR: Groq (whisper-large-v3-turbo) — cloud API, free tier
- LLM: OpenClaw → Gemini 3 Flash — local proxy on VPS port 18789
- TTS: EdgeTTS (en-US-AvaNeural) — Microsoft cloud, free

**Codebase Map:** `.planning/codebase/` (7 documents, mapped 2026-03-11)

## Constraints

- **Hardware**: ESP32-S3 with limited RAM — audio streaming must use Opus encoding
- **Network**: ESP32 connects via WiFi, VPS accessible on public IP <VPS_PUBLIC_IP>
- **Server**: Slim build only — no PyTorch, no local ASR/TTS models
- **ESP32 Board**: Must use `sp-esp32-s3-1.28-box` board type in menuconfig
- **Port**: COM7 for flashing

## Key Decisions

| Decision | Rationale | Outcome |
|----------|-----------|---------|
| Groq for ASR instead of local | VPS too slim for local whisper models, Groq free tier is fast | — Pending |
| EdgeTTS instead of local TTS | No PyTorch on slim build, EdgeTTS is free and high quality | — Pending |
| OpenClaw as LLM proxy | Already running for Telegram, avoids duplicate Gemini API keys | — Pending |
| Mirror Telegram→ESP32 conversations only | Code blocks and non-chat content not useful as speech | — Pending |
| WebSocket (not MQTT) for ESP32 | Simpler setup, xiaozhi-server already exposes WS endpoint | — Pending |

---
*Last updated: 2026-03-11 after initialization*

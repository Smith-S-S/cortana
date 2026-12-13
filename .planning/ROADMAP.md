# Roadmap: Cortana ESP32 + OpenClaw Integration

## Overview

Five sequential phases that build the full system from the ground up. The VPS server pipeline must be running before the ESP32 can connect to it. The ESP32 must be connected and verified before voice can be tested end-to-end. Telegram mirroring is layered on top once the core voice loop is proven. Each phase delivers a verifiable capability before the next begins.

## Phases

- [x] **Phase 1: Server Pipeline** - VPS xiaozhi-server running with full ASR → LLM → TTS pipeline (completed 2026-03-11)
- [x] **Phase 2: ESP32 Connection** - ESP32 firmware configured, flashed, and connected to VPS WebSocket (completed 2026-03-12)
- [x] **Phase 3: Voice Round-Trip** - End-to-end voice conversation working through the full system (completed 2026-03-13)
- [x] **Phase 4: Function Calls & MCP Tools** - Voice-driven device control via MCP tool calling (completed 2026-03-14)
- [x] **Phase 5: Telegram Mirroring** - Telegram conversation messages spoken aloud on the ESP32 (completed 2026-03-14)

## Phase Details

### Phase 1: Server Pipeline
**Goal**: The VPS xiaozhi-server is running and the full audio processing pipeline works — audio in, voice response out
**Plans:** 2/2 plans complete
- [x] 01-01-PLAN.md — Activate config and start xiaozhi-server on VPS
- [x] 01-02-PLAN.md — Verify ASR, LLM, and TTS pipeline stages

### Phase 2: ESP32 Connection
**Goal**: The ESP32 firmware is configured for the VPS, flashed to hardware, and successfully discovers and connects to the WebSocket endpoint
**Plans:** 2/2 plans complete
- [x] 02-01-PLAN.md — Configure OTA URL and build firmware for sp-esp32-s3-1.28-box
- [x] 02-02-PLAN.md — Flash to COM7, provision WiFi, verify VPS connection

### Phase 3: Voice Round-Trip
**Goal**: A complete voice interaction works — user presses button, speaks, and hears an AI voice response through the ESP32 speaker
**Plans:** 2/2 plans complete
- [x] 03-01-PLAN.md — Verify and tune server config for English voice pipeline and WebSocket connectivity
- [x] 03-02-PLAN.md — End-to-end voice round-trip test with human verification

### Phase 4: Function Calls & MCP Tools
**Goal**: The LLM can invoke MCP tools on the ESP32 via voice commands — user says "set volume to 50" and the device executes it
**Plans:** 2/2 plans complete
- [x] 04-01-PLAN.md — Configure VPS Intent for function_call mode and verify MCP tool discovery
- [x] 04-02-PLAN.md — End-to-end voice command test for volume and device status

### Phase 5: Telegram Mirroring
**Goal**: Conversation messages sent in Telegram are automatically spoken on the ESP32, filtered to exclude code blocks and non-chat content
**Plans:** 2/2 plans complete
- [x] 05-01-PLAN.md — Implement Telegram mirroring script with message filtering
- [x] 05-02-PLAN.md — Verify mirroring with manual Telegram message trigger

## Progress

**Execution Order:**
Phases execute in numeric order: 1 → 2 → 3 → 4 → 5

| Phase | Plans Complete | Status | Completed |
|-------|----------------|--------|-----------|
| 1. Server Pipeline | 2/2 | Complete   | 2026-03-11 |
| 2. ESP32 Connection | 2/2 | Complete   | 2026-03-12 |
| 3. Voice Round-Trip | 2/2 | Complete   | 2026-03-13 |
| 4. Function Calls & MCP Tools | 2/2 | Complete   | 2026-03-14 |
| 5. Telegram Mirroring | 2/2 | Complete   | 2026-03-14 |

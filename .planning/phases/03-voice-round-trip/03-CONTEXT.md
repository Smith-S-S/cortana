# Phase 3: Voice Round-Trip - Context

**Gathered:** 2026-03-12
**Status:** Ready for planning

<domain>
## Phase Boundary

Complete voice interaction loop — user presses button, speaks, and hears an AI voice response through the ESP32 speaker. The VPS processes audio through Groq ASR → OpenClaw/Gemini LLM → EdgeTTS pipeline. This phase wires up the existing firmware and server components for end-to-end voice conversations.

</domain>

<decisions>
## Implementation Decisions

### Conversation behavior
- After AI finishes speaking, listen for 5-6 seconds of silence before returning to idle
- Multi-turn conversation context using OpenClaw's existing session history — follow-up questions work naturally
- Button press while AI is speaking: interrupt immediately and start listening for new input
- No speech detected after button press: silent timeout, return to idle quietly (no message)

### Claude's Discretion
- Session reset timing — follow whatever session management xiaozhi-server already implements
- Audio feedback cue on button press — use firmware's default behavior
- Server config values (sample rates, Opus settings, VAD sensitivity) — use defaults
- Specific error message wording and emoji choices

</decisions>

<code_context>
## Existing Code Insights

### Reusable Assets
- `main/audio/audio_service.cc`: Full audio pipeline with 3 FreeRTOS tasks (input, output, Opus codec) — handles mic capture, encoding, decoding, speaker output
- `main/protocols/websocket_protocol.cc`: WebSocket protocol with binary frames for Opus audio and JSON for control messages
- `main/device_state_machine.cc`: State machine with Idle → Listening → Speaking transitions already defined
- `server/main/xiaozhi-server/core/connection.py`: ConnectionHandler manages full ASR → LLM → TTS pipeline per session
- `server/main/xiaozhi-server/core/websocket_server.py`: Server-side WebSocket handler

### Established Patterns
- Event-driven architecture: FreeRTOS event groups trigger state transitions (MAIN_EVENT_WAKE_WORD_DETECTED, MAIN_EVENT_SEND_AUDIO, etc.)
- Audio queues: audio_encode_queue → audio_send_queue (mic to server), audio_decode_queue → audio_playback_queue (server to speaker)
- Provider plugin system: ASR, LLM, TTS providers are config-driven slots in the server

### Integration Points
- ESP32 button handler triggers wake word / listening state transition
- WebSocket endpoint: `wss://<TAILSCALE_FUNNEL_HOST>:8000/xiaozhi/v1/`
- Server config: `data/.config.yaml` — ASR set to Groq, LLM to OpenClaw (port 18789), TTS to EdgeTTS
- Board target: sp-esp32-s3-1.28-box with ES8311 audio codec

</code_context>

<specifics>
## Specific Ideas

- OpenClaw already has session history — leverage it for multi-turn, don't reinvent

</specifics>

<deferred>
## Deferred Ideas

- **Charging-mode always-listening**: When ESP32 is charging, stay in listening mode indefinitely (no timeout). Requires power state detection in firmware.
- **Pipeline error messages**: Speak friendly TTS error messages with sad emoji on LCD when Groq/OpenClaw/EdgeTTS fails. Curious, cute message style with emojis, templated per error type.
- **Network auto-reconnect**: Auto-reconnect silently on WiFi/WebSocket drop, show friendly LCD message while reconnecting.

</deferred>

---

*Phase: 03-voice-round-trip*
*Context gathered: 2026-03-12*

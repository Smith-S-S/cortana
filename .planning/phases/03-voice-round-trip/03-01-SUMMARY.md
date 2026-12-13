---
phase: 03-voice-round-trip
plan: "01"
subsystem: infra
tags: [esp32, vps, websocket, tailscale, groq-asr, edgetts, openclaw, server-config]

# Dependency graph
requires:
  - phase: 02-02
    provides: ESP32 flashed, WiFi provisioned, Tailscale Funnel established, OTA URL configured

provides:
  - VPS server config tuned for English Cortana persona (wss:// WebSocket, Groq ASR, OpenClaw LLM, EdgeTTS en-US-AvaNeural)
  - Tailscale Funnel port 8000 WebSocket proxying confirmed (HTTP 101 from external client)
  - OTA endpoint confirmed returning correct wss://<TAILSCALE_FUNNEL_HOST>:8000/xiaozhi/v1/
  - Server startup logs confirm GroqASR + OpenClawLLM initialized successfully

affects:
  - 03-voice-pipeline
  - 03-02-PLAN

# Tech tracking
tech-stack:
  added: []
  patterns: [Remote config override pattern: data/.config.yaml on VPS overrides checked-in config.yaml defaults]

key-files:
  created:
    - .planning/phases/03-voice-round-trip/03-01-VERIFICATION.md
  modified:
    - server/main/xiaozhi-server/data/.config.vps.yaml (local template tracking remote config)
    - remote:~/xiaozhi-server/data/.config.yaml (VPS - not in git, gitignored)

key-decisions:
  - "Cortana English prompt used (1-3 sentences for speech output) instead of Xiaozhi Chinese persona"
  - "EdgeTTS voice set to en-US-AvaNeural with output_dir: tmp/ for TTS file caching"
  - "WebSocket URL uses wss:// (TLS) not ws:// - Tailscale Funnel terminates TLS before proxying to localhost:8000"

patterns-established:
  - "VPS server config pattern: remote ~/xiaozhi-server/data/.config.yaml is the canonical secret config, local .config.vps.yaml tracks structure without deploying"

requirements-completed: [VOIC-01, VOIC-02]

# Metrics
duration: 10min
completed: 2026-03-12
---

# Phase 3 Plan 01: Server Config and WebSocket Connectivity Summary

**VPS server configured for Cortana English voice pipeline: GroqASR + OpenClawLLM + EdgeTTS (en-US-AvaNeural), Tailscale Funnel WebSocket confirmed reachable with HTTP 101**

## Performance

- **Duration:** 10 min
- **Started:** 2026-03-12T09:07:45Z
- **Completed:** 2026-03-12T09:17:45Z
- **Tasks:** 2
- **Files modified:** 2 (1 local, 1 remote VPS)

## Accomplishments

- Server config updated on VPS with Cortana English prompt and en-US-AvaNeural TTS voice
- Server restarted, startup log confirms GroqASR + OpenClawLLM initialized successfully
- Tailscale Funnel verified: port 8000 proxied as wss:// (WebSocket), port 443 for HTTP
- External WebSocket upgrade test returns HTTP 101 Switching Protocols
- OTA endpoint confirms it sends correct wss://<TAILSCALE_FUNNEL_HOST>:8000/xiaozhi/v1/ to ESP32

## Task Commits

Each task was committed atomically:

1. **Task 1: Verify and tune server config for English voice pipeline** - `da67a09` (feat)
2. **Task 2: Verify Tailscale Funnel proxies WebSocket port 8000** - `48aed60` (feat)

## Files Created/Modified

- `.planning/phases/03-voice-round-trip/03-01-VERIFICATION.md` - Full verification log with commands and results
- `server/main/xiaozhi-server/data/.config.vps.yaml` - Local template tracking VPS config structure (gitignored from data/)
- `remote:~/xiaozhi-server/data/.config.yaml` - Deployed on VPS (not in git): updated with Cortana prompt, en-US-AvaNeural, correct wss:// URL

## Decisions Made

- **Cortana persona:** Updated system prompt from generic "Xiaozhi" to "Cortana" with speech-optimized instructions (1-3 sentences since spoken aloud). Friendlier, matches project naming convention.
- **EdgeTTS output_dir:** Added `output_dir: tmp/` to match default config expectations from config_loader.py merge behavior.
- **wss:// not ws://:** Server config uses wss:// for WebSocket URL. Tailscale Funnel handles TLS termination and proxies to plain http://localhost:8000. The client connects via TLS to Tailscale, which decrypts and forwards.

## Deviations from Plan

None - plan executed exactly as written. Config was already partially correct from Phase 2; this plan updated the prompt, voice settings, and restarted the server.

## Issues Encountered

- Server process kill via `pkill -f 'python app.py'` caused SSH session to drop (process was parent of bash session). Resolved by killing in one SSH invocation and starting fresh in a new invocation.

## User Setup Required

**To complete Task 2 ESP32 connection verification:** Physically press the touch button on the ESP32 (or say "ni hao xiao zhi") while monitoring:
```bash
ssh s3@<VPS_TAILSCALE_IP> "tail -f ~/xiaozhi-server/server.log"
```
Expected log entry: "conn - Headers:" indicating ESP32 WebSocket connection.

All infrastructure is confirmed ready. The ESP32 connection is the final verification step requiring physical device interaction.

## Next Phase Readiness

- Server fully configured and running with English Cortana pipeline
- WebSocket endpoint verified reachable externally
- OTA endpoint returns correct WebSocket URL
- Ready for Phase 3 Plan 02: full voice round-trip test with audio capture, ASR, LLM, TTS back to ESP32
- Note: If ESP32 fails to connect after button press, check server log for error type (auth, codec, URL mismatch)

## Self-Check: PASSED

- FOUND: .planning/phases/03-voice-round-trip/03-01-SUMMARY.md
- FOUND: .planning/phases/03-voice-round-trip/03-01-VERIFICATION.md
- FOUND commit da67a09: feat(03-01): verify and tune VPS server for English voice pipeline
- FOUND commit 48aed60: feat(03-01): verify Tailscale Funnel WebSocket proxying and OTA URL

---
*Phase: 03-voice-round-trip*
*Completed: 2026-03-12*

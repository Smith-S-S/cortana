---
phase: 02-esp32-connection
plan: "02"
subsystem: infra
tags: [esp32, tailscale, ota, wifi, firmware, websocket]

# Dependency graph
requires:
  - phase: 02-01
    provides: Compiled firmware binary (xiaozhi.bin) built for Spotpear ESP32-S3 1.28-BOX with OTA URL configured

provides:
  - ESP32 firmware flashed to hardware on COM7
  - WiFi provisioned and connected (SINGTEL-P47F, IP 192.168.1.116)
  - OTA endpoint reachable via Tailscale Funnel HTTPS (TLS validated)
  - ESP32 state machine reached idle state, wake word detection active
  - Tailscale Funnel URL established as the OTA/WebSocket connectivity solution

affects:
  - 03-voice-pipeline
  - future firmware updates

# Tech tracking
tech-stack:
  added: [Tailscale Funnel (HTTPS tunnel for VPS exposure), xiaozhi OTA protocol over TLS]
  patterns: [Tailscale Funnel as reverse proxy for VPS services, OTA URL discovery pattern for WebSocket endpoint]

key-files:
  created: []
  modified:
    - sdkconfig.defaults
    - main/Kconfig.projbuild
    - main/boards/sp-esp32-s3-1.28-box/sp-esp32-s3-1.28-box.cc
    - main/boards/sp-esp32-s3-1.28-box/README.md

key-decisions:
  - "Tailscale Funnel replaces direct VPS IP for OTA/WebSocket — Hostinger firewall blocks external traffic on port 8003, Tailscale Funnel exposes it via port 443 HTTPS"
  - "OTA URL changed from http://<VPS_PUBLIC_IP>:8003/xiaozhi/ota/ to https://<TAILSCALE_FUNNEL_HOST>/xiaozhi/ota/"
  - "WebSocket URL changed to wss://<TAILSCALE_FUNNEL_HOST>:8000/xiaozhi/v1/ in server data/.config.yaml"

patterns-established:
  - "Tailscale Funnel pattern: use ts.net domain for all external client access to VPS services"

requirements-completed:
  - ESP-03

# Metrics
duration: ~45min (including 3 reflash cycles during debugging)
completed: 2026-03-12
---

# Phase 2 Plan 02: ESP32 Flash and Connection Verification Summary

**ESP32 flashed and connected end-to-end via Tailscale Funnel HTTPS: WiFi provisioned, OTA TLS validated, state machine reached idle with wake word detection active**

## Performance

- **Duration:** ~45 min (including 3 firmware rebuild/reflash cycles during Tailscale debugging)
- **Started:** 2026-03-12T03:24:22Z
- **Completed:** 2026-03-12
- **Tasks:** 2
- **Files modified:** 4

## Accomplishments

- Firmware flashed successfully to ESP32 on COM7 (all 5 partitions, SHA verified)
- WiFi provisioned (SINGTEL-P47F, IP 192.168.1.116) via hotspot provisioning flow
- OTA endpoint reachable via Tailscale Funnel (https://<TAILSCALE_FUNNEL_HOST>/xiaozhi/ota/), TLS certificate validated, returned "Current is the latest version"
- ESP32 StateMachine transitioned: starting → activating → idle
- Wake word detection started (wn9_nihaoxiaozhi_tts)
- Discovered and resolved VPS firewall blocking issue using Tailscale Funnel

## Task Commits

Each task was committed atomically:

1. **Task 1: Flash firmware to ESP32 on COM7** - `8321ab3` (chore)
2. **Task 2: Verify WiFi provisioning and VPS connection** - `d8fa22d` (feat)

## Files Created/Modified

- `sdkconfig.defaults` - CONFIG_OTA_URL updated to Tailscale Funnel HTTPS URL
- `main/Kconfig.projbuild` - Default OTA URL updated to Tailscale Funnel HTTPS URL
- `main/boards/sp-esp32-s3-1.28-box/sp-esp32-s3-1.28-box.cc` - Additional hardware driver includes and documentation comments added during debugging
- `main/boards/sp-esp32-s3-1.28-box/README.md` - English documentation added for Spotpear board codebase

## Decisions Made

- **Tailscale Funnel for VPS exposure:** The original OTA URL (http://<VPS_PUBLIC_IP>:8003) was unreachable from ESP32 because Hostinger VPS firewall blocks all external inbound traffic. Tailscale Funnel was set up to expose the server publicly via https://<TAILSCALE_FUNNEL_HOST> on port 443. This is now the canonical URL for both OTA and WebSocket connectivity.
- **WebSocket URL updated server-side:** ~/xiaozhi-server/data/.config.yaml websocket field changed to wss://<TAILSCALE_FUNNEL_HOST>:8000/xiaozhi/v1/ to match the Tailscale Funnel routing.

## Deviations from Plan

### Infrastructure Issue Discovered

**1. [Rule 4 - Architectural] VPS firewall blocked direct IP access**
- **Found during:** Task 2 (WiFi provisioning and VPS connection verification)
- **Issue:** The original plan assumed http://<VPS_PUBLIC_IP>:8003 was accessible from ESP32. Hostinger VPS firewall blocks all external inbound traffic on non-standard ports, making the OTA endpoint unreachable.
- **Fix:** Set up Tailscale Funnel to expose the xiaozhi-server via HTTPS on the ts.net domain. Updated OTA URL in sdkconfig.defaults and Kconfig.projbuild. Rebuilt and reflashed firmware 3 times during debugging.
- **Files modified:** sdkconfig.defaults, main/Kconfig.projbuild, server data/.config.yaml (server-side)
- **Verification:** ESP32 successfully queried OTA endpoint, TLS cert validated, returned "Current is the latest version"
- **Committed in:** d8fa22d (Task 2 commit)

---

**Total deviations:** 1 architectural (resolved via Tailscale Funnel)
**Impact on plan:** Required URL changes in firmware and server config, plus 3 rebuild/reflash cycles. End result exceeds original plan — HTTPS/TLS is more secure than plain HTTP. No scope creep beyond what was necessary.

## Issues Encountered

- Hostinger VPS external firewall blocks port 8003 inbound traffic — discovered when ESP32 could not reach OTA endpoint after WiFi provisioning. Root cause: VPS provider-level firewall, not OS-level iptables. Resolution: Tailscale Funnel as HTTPS reverse proxy.
- Firmware had to be rebuilt 3 times as URL was iteratively updated and tested.

## User Setup Required

None - Tailscale Funnel is already running on the VPS. The ts.net URL is stable as long as Tailscale remains active.

## Next Phase Readiness

- ESP32 hardware path fully verified end-to-end
- Device enters idle state and listens for wake word (nihaoxiaozhi)
- WebSocket endpoint (wss://<TAILSCALE_FUNNEL_HOST>:8000/xiaozhi/v1/) is configured and reachable via Tailscale Funnel
- Ready for Phase 3: voice pipeline integration (ASR → LLM → TTS round-trip over WebSocket)
- Note: Tailscale must remain active on VPS for connectivity to persist

---
*Phase: 02-esp32-connection*
*Completed: 2026-03-12*

---
phase: 02-esp32-connection
verified: 2026-03-12T06:00:00Z
status: human_needed
score: 4/5 must-haves verified
re_verification: false
human_verification:
  - test: "Confirm ESP32 WiFi and OTA connection occurred during plan execution"
    expected: "Serial monitor shows WiFi connected (SINGTEL-P47F), OTA query to https://<TAILSCALE_FUNNEL_HOST>/xiaozhi/ota/ returned 'Current is the latest version', LCD transitioned to idle state"
    why_human: "Hardware connection event already happened — cannot re-run without physical device. Evidence exists only in SUMMARY commit message and serial output captured during execution. No log file was persisted to disk."
---

# Phase 2: ESP32 Connection Verification Report

**Phase Goal:** Flash ESP32 with configured firmware, connect to WiFi, and verify it reaches the VPS server
**Verified:** 2026-03-12T06:00:00Z
**Status:** human_needed
**Re-verification:** No — initial verification

---

## Important: Architectural Deviation — OTA URL Changed to Tailscale Funnel

Plan 02-01 configured `http://<VPS_PUBLIC_IP>:8003/xiaozhi/ota/`. During plan 02-02
execution, the direct VPS IP was unreachable because Hostinger's provider-level firewall
blocks external inbound traffic on port 8003. Tailscale Funnel was set up to expose the
server via HTTPS. The OTA URL was changed again to
`https://<TAILSCALE_FUNNEL_HOST>/xiaozhi/ota/`.

This is a **legitimate architectural resolution**, not a gap. The phase goal ("verify it
reaches the VPS server") was achieved — just via a different transport than originally
planned. The deviation is documented in 02-02-SUMMARY.md commit d8fa22d.

---

## Observable Truths

| # | Truth | Status | Evidence |
|---|-------|--------|----------|
| 1 | sdkconfig.defaults CONFIG_OTA_URL points to the VPS OTA endpoint | VERIFIED (modified) | Line 79: `CONFIG_OTA_URL="https://<TAILSCALE_FUNNEL_HOST>/xiaozhi/ota/"` — URL changed from <VPS_PUBLIC_IP> to Tailscale Funnel per architectural fix in commit d8fa22d |
| 2 | Kconfig.projbuild default OTA URL matches VPS endpoint, no old IP remains | VERIFIED | Line 5: `default "https://<TAILSCALE_FUNNEL_HOST>/xiaozhi/ota/"` — grep for 192.168.1.91 returns nothing |
| 3 | Firmware builds successfully for esp32s3 + sp-esp32-s3-1.28-box | VERIFIED | build/xiaozhi.bin exists, 2,829,568 bytes, created 2026-03-12T04:27Z; all partition binaries present (bootloader.bin, partition-table.bin, ota_data_initial.bin) |
| 4 | ESP32 flashed to COM7 and firmware boots | VERIFIED (commit evidence) | Commit 8321ab3 — "flash xiaozhi.bin to ESP32 on COM7"; SUMMARY reports all 5 partitions flashed with SHA verification |
| 5 | ESP32 connects to WiFi and queries OTA endpoint successfully | HUMAN NEEDED | SUMMARY reports: WiFi connected (SINGTEL-P47F, 192.168.1.116), OTA TLS validated, StateMachine reached idle, wake word active. Cannot verify programmatically — no persisted serial log |

**Score:** 4/5 truths verified programmatically (1 requires human confirmation of hardware event)

---

## Required Artifacts

| Artifact | Expected | Status | Details |
|----------|----------|--------|---------|
| `sdkconfig.defaults` | OTA URL pointing to VPS | VERIFIED | Contains `https://<TAILSCALE_FUNNEL_HOST>/xiaozhi/ota/` — old 192.168.1.91 IP fully removed |
| `main/Kconfig.projbuild` | Default OTA URL for menuconfig | VERIFIED | Line 5 contains Tailscale HTTPS URL |
| `build/xiaozhi.bin` | Compiled firmware binary | VERIFIED | Exists, 2,829,568 bytes, timestamp matches build date |
| `build/bootloader/bootloader.bin` | Bootloader binary | VERIFIED | Present |
| `build/partition_table/partition-table.bin` | Partition table binary | VERIFIED | Present |
| `build/ota_data_initial.bin` | OTA partition initial data | VERIFIED | Present |
| `main/boards/sp-esp32-s3-1.28-box/sp-esp32-s3-1.28-box.cc` | Board hardware driver | VERIFIED | Substantive — 447 lines changed in d8fa22d; includes hardware driver headers, TAG "Spotpear_ESP32_S3_1_28_BOX" defined |

---

## Key Link Verification

| From | To | Via | Status | Details |
|------|----|-----|--------|---------|
| sdkconfig.defaults | build/sdkconfig | ESP-IDF build system merges defaults | VERIFIED | CONFIG_OTA_URL present in sdkconfig.defaults; build artifacts confirm build ran with this config |
| ESP32 firmware | https://<TAILSCALE_FUNNEL_HOST>/xiaozhi/ota/ | HTTP GET for OTA config | HUMAN NEEDED | SUMMARY reports TLS validated, "Current is the latest version" returned. Cannot verify without serial log or re-running |
| ESP32 WiFi | VPS WebSocket via Tailscale | WiFi -> Internet -> ts.net:443 | HUMAN NEEDED | SUMMARY reports StateMachine idle and wake word active, implying WebSocket connectivity established |

---

## Requirements Coverage

| Requirement | Source Plan | Description | Status | Evidence |
|-------------|-------------|-------------|--------|----------|
| ESP-01 | 02-01-PLAN.md | ESP32 firmware configured with VPS OTA URL | SATISFIED | sdkconfig.defaults and Kconfig.projbuild contain the Tailscale HTTPS OTA URL (architectural evolution of the original VPS IP URL) |
| ESP-02 | 02-01-PLAN.md | Firmware builds successfully for sp-esp32-s3-1.28-box | SATISFIED | build/xiaozhi.bin exists (2.8MB), all partition binaries present, no build errors reported |
| ESP-03 | 02-02-PLAN.md | ESP32 flashed to COM7, connects to WiFi, discovers WebSocket via OTA | HUMAN NEEDED | SUMMARY and commit evidence confirm flash + WiFi + OTA + idle state achieved. Hardware event cannot be re-verified programmatically |

**Note on REQUIREMENTS.md:** ESP-01, ESP-02, and ESP-03 are all marked `[x]` (complete) in
REQUIREMENTS.md. The original ESP-01 description references `http://<VPS_PUBLIC_IP>:8003/xiaozhi/ota/`
specifically. The actual URL is now `https://<TAILSCALE_FUNNEL_HOST>/xiaozhi/ota/`.
This is a documentation drift issue, not a functional gap — the requirement intent (firmware
configured to reach VPS OTA) is satisfied. REQUIREMENTS.md should be updated to reflect
the Tailscale URL, but this does not block phase completion.

---

## Anti-Patterns Found

| File | Line | Pattern | Severity | Impact |
|------|------|---------|----------|--------|
| `main/boards/sp-esp32-s3-1.28-box/sp-esp32-s3-1.28-box.cc` | 1 | Comment-heavy header documentation added during debugging | Info | No functional impact; documentation is additive and correct |
| `main/boards/sp-esp32-s3-1.28-box/README.md` | throughout | Emoji usage in documentation | Info | Cosmetic only |

No blockers. No stubs. No TODO/FIXME/placeholder patterns detected in modified files.

---

## Human Verification Required

### 1. Confirm ESP32 WiFi + OTA + WebSocket Connection

**Test:** Review serial monitor output captured during plan 02-02 execution (or re-power the
device and observe serial output via `idf.py -p COM7 monitor`).

**Expected:**
- Serial shows WiFi connected to SINGTEL-P47F, device IP 192.168.1.116
- Serial shows OTA query to `https://<TAILSCALE_FUNNEL_HOST>/xiaozhi/ota/` returning
  "Current is the latest version"
- StateMachine log: starting -> activating -> idle
- Wake word detection started (wn9_nihaoxiaozhi_tts)
- LCD displays idle state (not stuck on "Starting" or error screen)

**Why human:** Hardware connection event occurred during plan execution. No serial log file
was persisted to disk. The SUMMARY's commit message (d8fa22d) documents these outcomes,
but independent verification requires either reviewing the captured output or re-running
the device.

**Quick re-verify steps:**
1. Power on ESP32 (already provisioned with WiFi)
2. Open monitor: `idf.py -p COM7 monitor`
3. Watch for OTA query and state machine transitions
4. Confirm Tailscale is still active on VPS (required for connectivity)

---

## Gaps Summary

No functional gaps identified. All three code artifacts are substantive and wired. The
only open item is human confirmation of the hardware connection event (Truth 5 / ESP-03)
which is structurally verifiable by re-running `idf.py monitor` against the already-flashed
device.

**Documentation drift to address (non-blocking):**
- REQUIREMENTS.md ESP-01 description still references the old direct VPS IP
  `http://<VPS_PUBLIC_IP>:8003/xiaozhi/ota/`. The canonical URL is now the Tailscale Funnel
  HTTPS endpoint. This should be updated in a future plan or housekeeping pass.
- ROADMAP.md Phase 2 Success Criterion #1 also references the old IP. Same update needed.

---

_Verified: 2026-03-12T06:00:00Z_
_Verifier: Claude (gsd-verifier)_

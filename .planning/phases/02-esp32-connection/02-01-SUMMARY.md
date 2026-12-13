---
phase: 02-esp32-connection
plan: 01
subsystem: infra
tags: [esp32, esp-idf, ota, firmware, build]

# Dependency graph
requires:
  - phase: 01-server-pipeline
    provides: VPS server running at <VPS_PUBLIC_IP> with OTA endpoint at :8003/xiaozhi/ota/
provides:
  - OTA URL pointing esp32 firmware to VPS at <VPS_PUBLIC_IP>:8003
  - Compiled firmware binary (build/xiaozhi.bin) for esp32s3 Spotpear 1.28-BOX board
affects:
  - 02-02 (flashing and connection verification)
  - Any plan requiring firmware to connect to the VPS

# Tech tracking
tech-stack:
  added: []
  patterns:
    - "ESP-IDF build via PowerShell with MSYSTEM env var unset (Git Bash sets MSYSTEM which idf.py rejects)"
    - "EIM-installed ESP-IDF at C:\\esp\\v5.5.3\\esp-idf with tools at C:\\Espressif\\tools"
    - "Board selection via sdkconfig append + reconfigure (not menuconfig)"

key-files:
  created: []
  modified:
    - sdkconfig.defaults
    - main/Kconfig.projbuild

key-decisions:
  - "OTA URL set to http://<VPS_PUBLIC_IP>:8003/xiaozhi/ota/ in both sdkconfig.defaults and Kconfig.projbuild"
  - "Board BOARD_TYPE_SPOTPEAR_ESP32_S3_1_28_BOX selected via sdkconfig echo+reconfigure pattern"
  - "ESP-IDF must be invoked via PowerShell with MSYSTEM unset — Git Bash shell sets MSYSTEM which causes idf.py to abort"

patterns-established:
  - "ESP-IDF build pattern: PowerShell + Remove-Item Env:\\MSYSTEM + explicit python venv path"

requirements-completed: [ESP-01, ESP-02]

# Metrics
duration: 25min
completed: 2026-03-12
---

# Phase 2 Plan 1: ESP32 Firmware Config and Build Summary

**CONFIG_OTA_URL updated to VPS IP <VPS_PUBLIC_IP>:8003 and xiaozhi.bin compiled clean for esp32s3 Spotpear 1.28-BOX (2.8MB, 31% flash remaining)**

## Performance

- **Duration:** ~25 min
- **Started:** 2026-03-12T03:00:00Z (approx)
- **Completed:** 2026-03-12T03:23:13Z
- **Tasks:** 2
- **Files modified:** 2

## Accomplishments

- Updated OTA URL from local dev IP (192.168.1.91) to VPS IP (<VPS_PUBLIC_IP>) in both sdkconfig.defaults and Kconfig.projbuild
- Configured board type BOARD_TYPE_SPOTPEAR_ESP32_S3_1_28_BOX in sdkconfig
- Built firmware successfully with idf.py build — zero errors, binary at build/xiaozhi.bin (2,829,552 bytes)

## Task Commits

1. **Task 1: Update OTA URL to VPS IP** - `e6c4b2d` (chore)
2. **Task 2: Build firmware for sp-esp32-s3-1.28-box** - `45148c1` (chore, empty commit — build artifacts are gitignored)

## Files Created/Modified

- `sdkconfig.defaults` - CONFIG_OTA_URL changed from 192.168.1.91 to <VPS_PUBLIC_IP>
- `main/Kconfig.projbuild` - Default OTA URL changed from 192.168.1.91 to <VPS_PUBLIC_IP>

## Decisions Made

- ESP-IDF must be invoked via PowerShell (not Git Bash) because Git Bash sets `MSYSTEM` env var which causes idf.py to abort with "MSys/Mingw is no longer supported"
- Used `Remove-Item Env:\MSYSTEM` in PowerShell before invoking idf.py to bypass this check
- EIM-installed ESP-IDF path: `C:\esp\v5.5.3\esp-idf`, Python venv: `C:\Espressif\tools\python\v5.5.3\venv`
- Board selection done by appending `CONFIG_BOARD_TYPE_SPOTPEAR_ESP32_S3_1_28_BOX=y` to sdkconfig then running `idf.py reconfigure`

## Deviations from Plan

### Auto-fixed Issues

**1. [Rule 3 - Blocking] ESP-IDF environment setup via PowerShell workaround**
- **Found during:** Task 2 (Build firmware)
- **Issue:** `idf.py` not in PATH; Git Bash MSYSTEM var causes idf.py to abort; export.ps1 expected wrong python venv path
- **Fix:** Invoked idf.py via PowerShell with MSYSTEM unset and explicit PATH including cmake, ninja, xtensa-esp-elf toolchain, and venv Scripts
- **Files modified:** None (runtime env only)
- **Verification:** `idf.py build` completed with exit code 0, build/xiaozhi.bin created
- **Committed in:** 45148c1 (Task 2 commit)

---

**Total deviations:** 1 auto-fixed (blocking environment setup)
**Impact on plan:** Environment workaround was necessary for build to proceed. No scope creep. Plan result achieved.

## Issues Encountered

- ESP-IDF EIM installer puts the Python venv at `C:\Espressif\tools\python\v5.5.3\venv` but export.ps1 expects `C:\Espressif\tools\python_env\idf5.5_py3.12_env`. Worked around by passing explicit Python path directly to idf.py rather than sourcing export.ps1.

## User Setup Required

None - no external service configuration required.

## Next Phase Readiness

- Firmware binary ready at `build/xiaozhi.bin` with correct OTA URL for VPS
- Flash command for esp32s3: `python -m esptool --chip esp32s3 -b 460800 --before default_reset --after hard_reset write_flash --flash_mode dio --flash_size 16MB --flash_freq 80m 0x0 build\bootloader\bootloader.bin 0x8000 build\partition_table\partition-table.bin 0xd000 build\ota_data_initial.bin 0x20000 build\xiaozhi.bin 0x800000 build\generated_assets.bin`
- Ready for Plan 02-02: Flash firmware and verify ESP32 connects to VPS WebSocket

## Self-Check: PASSED

- sdkconfig.defaults: FOUND (contains VPS OTA URL)
- main/Kconfig.projbuild: FOUND (contains VPS OTA URL)
- build/xiaozhi.bin: FOUND (2,829,552 bytes)
- Commit e6c4b2d: FOUND (Task 1 — OTA URL update)
- Commit 45148c1: FOUND (Task 2 — firmware build)

---
*Phase: 02-esp32-connection*
*Completed: 2026-03-12*

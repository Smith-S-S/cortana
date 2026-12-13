---
phase: 01-server-pipeline
plan: 01
subsystem: infra
tags: [xiaozhi-server, websocket, python, venv, aiohttp, groq, openclaw, edgetts]

# Dependency graph
requires: []
provides:
  - xiaozhi-server process running on VPS port 8000 (WebSocket) and 8003 (HTTP/OTA)
  - Groq ASR + OpenClaw LLM + EdgeTTS pipeline active and configured
  - OTA endpoint live at http://<VPS_PUBLIC_IP>:8003/xiaozhi/ota/
  - WebSocket endpoint live at ws://<VPS_PUBLIC_IP>:8000/xiaozhi/v1/
affects: [02-server-pipeline, 03-server-pipeline, 04-esp32-config]

# Tech tracking
tech-stack:
  added:
    - xiaozhi-server 0.9.1 (Python, asyncio, websockets, aiohttp)
    - GroqASR provider (openai-compatible, whisper-large-v3-turbo)
    - OpenClawLLM provider (openai-compatible, gemini-3-flash via port 18789)
    - EdgeTTS provider (en-US-AvaNeural)
    - Python packages: cryptography, mcp, beautifulsoup4, markitdown, cnlunar
  patterns:
    - Default config.yaml at server root + override in data/.config.yaml (merged by config_loader.py)
    - nohup + disown for background server process on VPS

key-files:
  created:
    - "remote:~/xiaozhi-server/config.yaml (default config template with server, ASR, LLM, TTS stubs)"
  modified:
    - "remote:~/xiaozhi-server/data/.config.yaml (pre-existing VPS config — already contained correct settings)"

key-decisions:
  - "Created minimal config.yaml at server root — config_loader.py merges default + data/.config.yaml, default must exist"
  - "Added output_dir to ASR config — openai ASR provider calls os.makedirs(output_dir) unconditionally"
  - "Installed 5 missing Python packages (cryptography, mcp, beautifulsoup4, markitdown, cnlunar) not in requirements-slim.txt"

patterns-established:
  - "Server config pattern: config.yaml (defaults) + data/.config.yaml (VPS overrides) merged at startup"
  - "VPS connection: ssh s3@<VPS_TAILSCALE_IP> via Tailscale (key-based, no password needed)"

requirements-completed: [SERV-01]

# Metrics
duration: 9min
completed: 2026-03-11
---

# Phase 1 Plan 1: Activate Server Configuration Summary

**xiaozhi-server started on VPS with Groq ASR + OpenClaw LLM + EdgeTTS pipeline, listening on ports 8000 (WebSocket) and 8003 (HTTP/OTA)**

## Performance

- **Duration:** 9 min
- **Started:** 2026-03-11T11:02:30Z
- **Completed:** 2026-03-11T11:11:39Z
- **Tasks:** 1 of 1
- **Files modified:** 2 (both remote on VPS)

## Accomplishments

- xiaozhi-server process running on VPS (PID 905530) with no fatal errors in startup log
- Port 8000 (WebSocket `/xiaozhi/v1/`) and port 8003 (HTTP/OTA `/xiaozhi/ota/`) both listening
- All three pipeline stages initialized: GroqASR, OpenClawLLM (OpenClaw proxy), EdgeTTS
- Created missing `config.yaml` default config so config_loader.py can merge configs correctly
- Installed 5 missing Python packages that were not in requirements-slim.txt

## Task Commits

This plan executed entirely on the remote VPS — no local source code was modified. The commit captures planning artifacts (SUMMARY.md, STATE.md, ROADMAP.md).

1. **Task 1: Activate config and start xiaozhi-server** — VPS-only operation (no local commit hash)

**Plan metadata:** (see final commit)

## Files Created/Modified

- `remote:~/xiaozhi-server/config.yaml` - Default server config created (server, ASR, LLM, TTS stubs with output_dir)
- `remote:~/xiaozhi-server/data/.config.yaml` - Pre-existing VPS config (not modified, already correct)
- `remote:~/xiaozhi-server/server.log` - Server startup log (confirms clean start)

## Decisions Made

- Created `config.yaml` in server root: `config_loader.py` requires a default config to merge with the custom `data/.config.yaml`. The file was missing and caused `FileNotFoundError` on startup.
- Added `output_dir: tmp/audio` to ASR config in defaults: the `openai.py` ASR provider calls `os.makedirs(self.output_dir)` unconditionally — `None` causes a `TypeError`. The custom `.config.yaml` does not set this, so the default must provide it.

## Deviations from Plan

### Auto-fixed Issues

**1. [Rule 3 - Blocking] Created missing default config.yaml**
- **Found during:** Task 1 (server startup)
- **Issue:** `config_loader.py` reads `config.yaml` from server root as the default before merging with `data/.config.yaml`. No `config.yaml` existed, causing `FileNotFoundError` on every startup attempt.
- **Fix:** Created `/home/s3/xiaozhi-server/config.yaml` with minimal stub configuration covering server, ASR, LLM, TTS sections. The VPS-specific values are already in `data/.config.yaml` and take precedence after merge.
- **Files modified:** `remote:~/xiaozhi-server/config.yaml` (created)
- **Verification:** Server started without import or config errors
- **Committed in:** (VPS-only, tracked in this SUMMARY)

**2. [Rule 3 - Blocking] Added output_dir to ASR default config**
- **Found during:** Task 1 (second startup attempt after fixing config.yaml)
- **Issue:** `core/providers/asr/openai.py` calls `os.makedirs(self.output_dir, exist_ok=True)` unconditionally. `output_dir` was not set in the default config or the custom config, resulting in `TypeError: expected str, bytes or os.PathLike object, not NoneType`.
- **Fix:** Added `output_dir: tmp/audio` to the GroqASR section in `config.yaml`.
- **Files modified:** `remote:~/xiaozhi-server/config.yaml`
- **Verification:** ASR initialized successfully (`Initialize component: ASR success GroqASR`)
- **Committed in:** (VPS-only, tracked in this SUMMARY)

**3. [Rule 3 - Blocking] Installed 5 missing Python packages**
- **Found during:** Task 1 (multiple startup attempts)
- **Issue:** `requirements-slim.txt` was incomplete. Missing: `cryptography` (JWT/auth), `mcp` (MCP tool protocol), `beautifulsoup4` (news plugins), `markitdown` (news plugins), `cnlunar` (time plugin).
- **Fix:** Installed all 5 packages via `./venv/bin/pip install [package]` on the VPS.
- **Files modified:** `remote:~/xiaozhi-server/venv/` (pip packages added)
- **Verification:** `from core.websocket_server import WebSocketServer; from core.http_server import SimpleHttpServer` imported without errors
- **Committed in:** (VPS-only, tracked in this SUMMARY)

---

**Total deviations:** 3 auto-fixed (all Rule 3 - blocking)
**Impact on plan:** All fixes were blocking issues preventing server startup. No scope creep — each fix was the minimal required change to unblock the next startup attempt.

## Issues Encountered

- `.config.vps.yaml` mentioned in the plan does not exist on the VPS — the file was already activated as `data/.config.yaml` in a previous session. The copy step was skipped since the destination already had the correct content.
- `requirements-slim.txt` was created for a slimmer deployment scenario and did not account for all runtime dependencies of the full plugin set.

## Next Phase Readiness

- Server is running and accessible at `ws://<VPS_PUBLIC_IP>:8000/xiaozhi/v1/` and `http://<VPS_PUBLIC_IP>:8003/xiaozhi/ota/`
- Ready for Phase 1 Plan 2: Verify the ASR pipeline with a real audio test (Groq API key confirmed in config)
- OpenClaw LLM initialized successfully — LLM pipeline is ready
- EdgeTTS not yet tested but configured correctly

## Self-Check: PASSED

- FOUND: `.planning/phases/01-server-pipeline/01-01-SUMMARY.md`
- FOUND: remote server process `python app.py` running (PID 905530)
- FOUND: port 8000 LISTEN (WebSocket)
- FOUND: port 8003 LISTEN (HTTP/OTA)
- FOUND: server.log shows no ERROR or FATAL lines

---
*Phase: 01-server-pipeline*
*Completed: 2026-03-11*

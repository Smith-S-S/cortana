---
phase: 04-function-calls-mcp-tools
plan: "01"
subsystem: infra
tags: [intent, function-call, mcp, tools, vps-config, esp32]

# Dependency graph
requires:
  - phase: 03-01
    provides: VPS server running with Cortana pipeline (GroqASR, OpenClawLLM, EdgeTTS), Tailscale Funnel WebSocket

provides:
  - VPS Intent module configured as function_call mode
  - Server function plugins loaded (change_role, weather, news, exit_intent, music, etc.)
  - MCP tool discovery pipeline verified in code (hello -> init -> tool list -> ready -> LLM tools param)
  - Prompt updated with tool awareness for volume/brightness control

affects:
  - 04-02-PLAN (voice command test depends on tools being discovered)

# Tech tracking
tech-stack:
  added: []
  patterns: [Intent function_call config pattern: selected_module.Intent + Intent section with type and functions list]

key-files:
  created:
    - .planning/phases/04-function-calls-mcp-tools/04-01-VERIFICATION.md
  modified:
    - server/main/xiaozhi-server/data/.config.vps.yaml (local template with Intent config)
    - remote:~/xiaozhi-server/data/.config.yaml (VPS canonical config)

key-decisions:
  - "Intent function_call mode enabled on VPS -- required for LLM to receive tools in function-calling interface"
  - "Prompt updated with tool awareness -- LLM now instructed to use tools for volume/brightness control"
  - "ESP32 WebSocket is on-demand (button press only) -- MCP tool discovery requires user interaction"

patterns-established:
  - "Intent config pattern: selected_module.Intent: function_call + Intent: { function_call: { type: function_call, functions: [] } }"

requirements-completed: [FUNC-01, FUNC-04]

# Metrics
duration: 14min
completed: 2026-03-14
---

# Phase 4 Plan 01: Intent Function Call Config and MCP Tool Discovery Summary

**VPS Intent module set to function_call mode with MCP tool discovery pipeline verified server-side; ESP32 MCP tools will flow to LLM on next wake button press**

## Performance

- **Duration:** 14 min
- **Started:** 2026-03-14T05:09:39Z
- **Completed:** 2026-03-14T05:23:39Z
- **Tasks:** 2
- **Files modified:** 2 (1 local template, 1 remote VPS config)

## Accomplishments

- VPS config updated with Intent: function_call in selected_module and Intent section
- Server restarted successfully, logs confirm "Initialize component: Intent success function_call"
- 11 server-side function plugins loaded (change_role, weather, news, exit_intent, music, etc.)
- Prompt updated with tool awareness for volume/brightness control
- MCP pipeline code path verified end-to-end: helloHandle -> MCPClient -> mcp_handler -> func_handler -> LLM tools param
- ESP32 confirmed online (OTA check at 05:12:47, firmware 2.2.3, IP 192.168.1.116)

## Task Commits

Each task was committed atomically:

1. **Task 1: Update VPS config with Intent function_call and restart server** - `c4ba49e` (feat)
2. **Task 2: Verify MCP tool discovery pipeline** - `4944f8e` (feat)

## Files Created/Modified

- `server/main/xiaozhi-server/data/.config.vps.yaml` - Local template tracking VPS config, added Intent section
- `remote:~/xiaozhi-server/data/.config.yaml` - VPS canonical config, added Intent function_call config
- `.planning/phases/04-function-calls-mcp-tools/04-01-VERIFICATION.md` - Full verification log with code path analysis

## Decisions Made

- **Intent function_call mode:** Required for LLM to receive MCP tools via the `tools` parameter in OpenAI API calls. Without this, the server uses `response()` instead of `response_with_functions()`.
- **Prompt tool awareness:** Added tool instruction to system prompt so the LLM knows to use available tools for device control (volume, brightness). This is separate from the tools being passed via API -- the prompt provides behavioral guidance.
- **Server uses venv:** Server must be started with `source venv/bin/activate && python app.py`, not bare `python3`. System python lacks aioconsole and other deps.

## Deviations from Plan

### Auto-fixed Issues

**1. [Rule 3 - Blocking] Used venv instead of bare python3 for server start**
- **Found during:** Task 1 (server restart)
- **Issue:** `python app.py` failed with "No such file or directory", `python3 app.py` failed with "No module named 'aioconsole'"
- **Fix:** Used `source venv/bin/activate && python app.py` to start server within virtualenv
- **Files modified:** None (runtime fix)
- **Verification:** Server started successfully with all components initialized
- **Committed in:** c4ba49e (Task 1 commit)

---

**Total deviations:** 1 auto-fixed (1 blocking)
**Impact on plan:** Minor runtime fix. No scope creep.

## Issues Encountered

- Server process kill via `pkill -f 'python app.py'` drops SSH session (same issue from Phase 3). Resolved by killing in one SSH invocation and starting in a fresh one.
- ESP32 WebSocket connects only on wake button press, not persistently. The firmware's `WebsocketProtocol::Start()` returns immediately with comment "Only connect to server when audio channel is needed." MCP tool discovery could not be observed in real-time without user button press.

## User Setup Required

**To verify MCP tool discovery:** Press the wake button on the ESP32 while monitoring server logs:
```bash
ssh s3@<VPS_TAILSCALE_IP> "tail -f ~/xiaozhi-server/server.log"
```
Expected log lines after button press:
- "Client supports MCP" / MCP initialization
- "Number of tools supported by client device: N" (N >= 3)
- "All tools retrieved, MCP client ready"
- "Currently supported functions:" with tool names

## Next Phase Readiness

- Server configured and running with Intent function_call mode
- MCP pipeline code verified server-side (all code paths confirmed)
- ESP32 online and doing OTA checks (WiFi connected)
- Ready for Plan 04-02: voice command test (requires ESP32 button press to trigger WebSocket + MCP tool discovery + voice interaction)
- Note: If MCP tools don't appear after button press, check if ESP32 hello message includes `features: {mcp: true}`

---
*Phase: 04-function-calls-mcp-tools*
*Completed: 2026-03-14*

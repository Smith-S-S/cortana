# CEO Review: Voice Pipeline Fixes

**Branch:** main | **Mode:** HOLD SCOPE | **Date:** 2026-03-29
**Scope:** Voice pipeline changes only (Edge TTS streaming, audio chunk processing, TTS text display, Doubao async). Robot face UI and timer UI excluded per user decision.

---

## Context

The xiaozhi-esp32 project completed its 5-phase roadmap (server pipeline → ESP32 connection → voice round-trip → MCP tools → Telegram mirroring). A strategic pivot to OpenClaw bridge is in progress. The uncommitted changes include voice pipeline improvements intended to enable streaming TTS and display spoken text on the ESP32 screen. The core goal: reduce TTS latency via streaming and show the user what the AI is saying.

---

## Recommended Actions

**SHIP NOW (Approach A — safe):**
1. `server/main/xiaozhi-server/core/handle/sendAudioHandle.py:24` — send text in TTS start message (**keep as-is**)
2. `main/application.cc:527-531` — display text on TTS start (**keep as-is**)
3. Add `ESP_LOGI` to the TTS start text handler in `application.cc` for observability parity with `sentence_start` handler

**DO NOT SHIP (revert or defer):**
4. `server/main/xiaozhi-server/core/providers/tts/edge.py` — **REVERT** streaming generator change (breaks all Edge TTS — callers in base.py use `asyncio.run()` expecting return value, not async generator)
5. `server/main/xiaozhi-server/core/utils/util.py` — **REMOVE** `audio_chunk_to_data_stream()` (dead code with silent `except: pass`)
6. `server/main/xiaozhi-server/core/providers/tts/doubao.py` — **DEFER** httpx migration (safe but untested)
7. `server/main/xiaozhi-server/requirements.txt` and `requirements-slim.txt` — **DEFER** python-telegram-bot addition (unrelated)
8. `server/main/xiaozhi-server/core/connection.py` — **REVERT** (just a blank line, no semantic change)

---

## Why Edge TTS Change is Broken

The diff changes `edge.py`'s `text_to_speak()` from returning bytes to yielding chunks (async generator via `yield`). But `base.py` callers do:
```python
audio_bytes = asyncio.run(self.text_to_speak(text, None))  # expects return value
```
An async generator returns an async iterator object, not bytes. Result: `audio_bytes` will be a generator object, the `if audio_bytes:` check passes (truthy), but `audio_bytes_to_data_stream()` receives a generator instead of bytes and crashes. **No audio will be produced.**

---

## Key Files

| File | Action | Lines |
|------|--------|-------|
| `server/main/xiaozhi-server/core/handle/sendAudioHandle.py` | KEEP change (line 24: `None` → `text`) | 1 line |
| `main/application.cc` | KEEP change (lines 527-531: display TTS text) + ADD `ESP_LOGI` | 6+1 lines |
| `server/main/xiaozhi-server/core/providers/tts/edge.py` | REVERT to original (non-streaming) | Full revert |
| `server/main/xiaozhi-server/core/utils/util.py` | REMOVE `audio_chunk_to_data_stream()` function | Remove lines 345-365 |
| `server/main/xiaozhi-server/core/providers/tts/doubao.py` | REVERT (defer to separate PR) | Full revert |
| `server/main/xiaozhi-server/core/providers/tts/base.py` | NO CHANGES needed | — |

---

## Deployment Order

1. Deploy `sendAudioHandle.py` to VPS (backward-compatible — old ESP32 ignores text field)
2. Flash updated `application.cc` to ESP32
3. Verify: Send voice command, check ESP32 screen shows response text

## Verification

- Manual test: Press button, speak, verify ESP32 LCD shows the AI's response text
- Server log: Confirm `tts start` message includes `"text"` field in WebSocket JSON
- Regression: Verify audio still plays correctly (Edge TTS not broken)

---

## Deferred TODOs

**TODO 1: Edge TTS Streaming (P2, Effort: M)**
- Properly implement streaming Edge TTS with chunk-level Opus encoding
- Modify `base.py` to detect async generator TTS providers
- Add MP3 frame accumulation buffer
- Wire `audio_chunk_to_data_stream` with proper error handling

**TODO 2: Doubao TTS Async Migration (P3, Effort: S)**
- Migrate from sync `requests` to async `httpx`
- Test with real Doubao credentials

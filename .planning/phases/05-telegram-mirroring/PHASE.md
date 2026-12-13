# Phase 5: Telegram Mirroring

**Objective:** Automatically mirror Telegram conversation messages to the ESP32 speaker.

## Requirements

- **TELE-01**: Telegram conversation messages forwarded to ESP32 via xiaozhi-server
- **TELE-02**: Non-conversational content (code blocks, images, commands) filtered out before forwarding
- **TELE-03**: ESP32 speaks mirrored Telegram messages via TTS through speaker

## Success Criteria

1. A plain text conversation message sent in the Telegram bot chat is forwarded to the ESP32 via xiaozhi-server.
2. Messages containing code blocks, command outputs, or non-conversational content are filtered and not forwarded.
3. The ESP32 speaks the mirrored Telegram message aloud through the speaker via TTS.

## Tasks

### Task 1: Research & Setup
- Identify/Confirm the Telegram Bot API to be used.
- Confirm `xiaozhi-server` HTTP API accessibility on the VPS.
- Verify `python-telegram-bot` or `aiogram` availability in the environment.

### Task 2: Implement Mirroring Bot Script
- Create `server/scripts/telegram_mirror.py`.
- Implement Telegram message listener.
- Implement regex-based filtering for:
    - Code blocks (` ``` `)
    - Markdown styling (optional, keep it clean for TTS)
    - Commands (`/start`, etc.)
- Implement HTTP POST call to `http://localhost:8003/xiaozhi/speak`.

### Task 3: Integration & Testing
- Run `xiaozhi-server` and `telegram_mirror.py`.
- Send messages to the Telegram bot and verify:
    - Text message: Spoken on ESP32.
    - Message with code block: Filtered (code removed or whole message skipped).
    - Bot command: Ignored.

## System Design (Mermaid)

```mermaid
graph TD
    User[Telegram User] -->|Message| Telegram[Telegram Bot]
    Telegram -->|Filter & Forward| MirrorScript[telegram_mirror.py]
    MirrorScript -->|HTTP POST /xiaozhi/speak| Server[xiaozhi-server]
    Server -->|TTS Stream| ESP32[ESP32 Device]
    ESP32 -->|Audio Out| Speaker[Speaker]
```

## Implementation Plan

### 05-01-PLAN.md: Implement Telegram Mirroring Script
- **Goal**: Functional script that listens to Telegram and calls server speak API.
- **Verification**: Script logs show message received and forwarded.

### 05-02-PLAN.md: End-to-End Verification
- **Goal**: Real-world verification of voice output from Telegram message.
- **Verification**: Human confirms message content spoken correctly.

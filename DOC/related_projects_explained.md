# Related Projects — What They Are, Why You Need Them, and When

## How This All Fits Together

Your ESP32 device is the **client** (the thing you talk to). It does NOT run the AI model itself — it only captures your voice, sends it to a **server**, and plays back the response. The server does the heavy lifting (speech-to-text, AI thinking, text-to-speech).

```
┌─────────────────┐         ┌──────────────────────────┐
│  Your ESP32      │ ◄─────► │  Server                  │
│  (this repo)     │  Wi-Fi  │  (processes AI + voice)   │
│                  │         │                          │
│  Captures voice  │         │  ASR → LLM → TTS         │
│  Plays audio     │         │  (Qwen / DeepSeek / etc)  │
│  Controls LED    │         │                          │
└─────────────────┘         └──────────────────────────┘
```

Right now, your device connects to **xiaozhi.me** (the official free cloud server). The links below are **alternatives and tools** — most are optional.

---

## Server Projects

These are **alternative backends** you can run on your own PC instead of xiaozhi.me.

### 1. [xinnan-tech/xiaozhi-esp32-server](https://github.com/xinnan-tech/xiaozhi-esp32-server) — Python Server

| | |
|---|---|
| **What** | A self-hosted server written in Python that replaces xiaozhi.me |
| **Why needed** | If you want full control: use your own LLM (Ollama, OpenAI API, local models), custom TTS voices, no dependency on xiaozhi.me |
| **When needed** | When you want to run everything locally or customize the AI behavior beyond what xiaozhi.me offers |
| **Required?** | **No.** Your device works fine with xiaozhi.me right now |
| **Example** | You want the AI to use GPT-4 instead of Qwen → deploy this server, configure it with your OpenAI API key, point your ESP32 to it |

### 2. [joey-zhou/xiaozhi-esp32-server-java](https://github.com/joey-zhou/xiaozhi-esp32-server-java) — Java Server

| | |
|---|---|
| **What** | Same concept as #1, but written in Java |
| **Why needed** | Same reason — self-hosted AI server. Pick this if you prefer Java |
| **When needed** | Same as #1 |
| **Required?** | **No** |

### 3. [AnimeAIChat/xiaozhi-server-go](https://github.com/AnimeAIChat/xiaozhi-server-go) — Go Server

| | |
|---|---|
| **What** | Same concept, written in Go |
| **Required?** | **No** |

### 4. [hackers365/xiaozhi-esp32-server-golang](https://github.com/hackers365/xiaozhi-esp32-server-golang) — Go Server (Alternative)

| | |
|---|---|
| **What** | Another Go implementation |
| **Required?** | **No** |

> **Bottom line for servers:** You only need ONE of these if you decide to stop using xiaozhi.me. The Python server (#1) is the most popular and best documented. You can address this later — no rush.

---

## Client Projects

These are **alternative clients** — different devices/platforms that speak the same protocol as your ESP32.

### 5. [huangjunsen0406/py-xiaozhi](https://github.com/huangjunsen0406/py-xiaozhi) — Python Client

| | |
|---|---|
| **What** | A Python script that acts as a XiaoZhi device using your PC's microphone/speakers |
| **Why needed** | Testing and debugging. You can talk to the same server from your PC without needing the ESP32 hardware |
| **When needed** | When developing a custom server and want to test quickly without flashing hardware |
| **Required?** | **No** |
| **Example** | You're writing a local server and want to test if it responds correctly — run this Python client on your PC instead of reflashing the ESP32 each time |

### 6. [TOM88812/xiaozhi-android-client](https://github.com/TOM88812/xiaozhi-android-client) — Android Client

| | |
|---|---|
| **What** | An Android app that acts as a XiaoZhi device |
| **Why needed** | If you want to talk to your AI server from your phone |
| **Required?** | **No.** Not related to your ESP32 at all |

### 7. [100askTeam/xiaozhi-linux](https://github.com/100askTeam/xiaozhi-linux) — Linux Client

| | |
|---|---|
| **What** | A Linux-based client (for Raspberry Pi, Linux PCs, etc.) |
| **Required?** | **No** |

### 8. [78/xiaozhi-sf32](https://github.com/78/xiaozhi-sf32) — Bluetooth Chip Firmware

| | |
|---|---|
| **What** | Firmware for Sichuan's Bluetooth chips to work as XiaoZhi clients |
| **Required?** | **No.** Different hardware entirely |

### 9. [QuecPython/solution-xiaozhiAI](https://github.com/QuecPython/solution-xiaozhiAI) — QuecPython Firmware

| | |
|---|---|
| **What** | Firmware for Quectel 4G modules using MicroPython |
| **Required?** | **No.** Different hardware entirely |

> **Bottom line for clients:** None of these are needed for your ESP32. They're for people who want the same AI assistant on other platforms (PC, phone, Raspberry Pi). The Python client (#5) could be useful for testing if you build a local server.

---

## Custom Assets Tools

### 10. [78/xiaozhi-assets-generator](https://github.com/78/xiaozhi-assets-generator) — Custom Assets Generator

| | |
|---|---|
| **What** | A web-based tool to create custom wake words, fonts, emojis, and chat backgrounds for your device |
| **Why needed** | To personalize the look and feel of your device (different emoji set, custom font, different wake word sound) |
| **When needed** | When you want to customize the visual experience |
| **Required?** | **No, but nice to have.** Your device works perfectly with the defaults |
| **Example** | You want custom emoji expressions on the round display → use this tool to generate an assets package → flash it to your device |

---

## Summary Table

| # | Project | Type | Required Now? | When You'd Need It |
|---|---|---|---|---|
| 1 | xiaozhi-esp32-server (Python) | Server | **No** | When you want to self-host the AI instead of using xiaozhi.me |
| 2 | xiaozhi-esp32-server-java | Server | **No** | Same, if you prefer Java |
| 3 | xiaozhi-server-go | Server | **No** | Same, if you prefer Go |
| 4 | xiaozhi-esp32-server-golang | Server | **No** | Same, alternative Go impl |
| 5 | py-xiaozhi (Python client) | Client | **No** | Testing/debugging a custom server from your PC |
| 6 | xiaozhi-android-client | Client | **No** | Running the assistant on your phone |
| 7 | xiaozhi-linux | Client | **No** | Running on Raspberry Pi / Linux |
| 8 | xiaozhi-sf32 | Client | **No** | Completely different hardware |
| 9 | solution-xiaozhiAI | Client | **No** | Completely different hardware |
| 10 | xiaozhi-assets-generator | Tool | **No** | Customizing emojis, fonts, wake words |

---

## What Should You Do Right Now?

**Nothing.** None of these are required for your current setup. Your ESP32 is already working with xiaozhi.me, and all customization of your device firmware happens in this repo.

**When to revisit:**

- **Want to use a different LLM (GPT-4, Claude, Llama, etc.)?** → Deploy the Python server (#1)
- **Want to test server changes without reflashing hardware?** → Use the Python client (#5)
- **Want custom emojis on your round screen?** → Use the assets generator (#10)
- **Everything else?** → Not relevant to your project

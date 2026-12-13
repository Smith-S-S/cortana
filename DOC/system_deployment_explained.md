# How the System Works — Deployment, Speed, and Behind-the-Scenes Breakdown

## Your Setup Right Now

You bought a **Spotpear ESP32-S3 1.28" Round LCD** device, connected it to Wi-Fi, and it "just works" — you talk, it responds almost instantly. Here's everything happening behind the scenes in that split second.

---

## Where Is the Server Deployed?

Your device connects to **xiaozhi.me** — the official cloud server operated by the project creators (虾哥/Xiage, based in China).

```
Your ESP32                    Internet                   xiaozhi.me Cloud
┌────────────┐              ┌──────┐              ┌─────────────────────┐
│ Spotpear   │───Wi-Fi───►  │ Your │───Internet──►│  Beijing/Shanghai   │
│ ESP32-S3   │              │Router│              │  Cloud Servers      │
│ 1.28" LCD  │◄─────────────│      │◄─────────────│                     │
└────────────┘              └──────┘              │  ASR + LLM + TTS    │
                                                  └─────────────────────┘
```

| Detail | Info |
|---|---|
| **Server URL** | `wss://xiaozhi.me` (WebSocket over TLS) |
| **Server location** | Cloud servers in China (likely Alibaba Cloud, since they use Qwen) |
| **Protocol** | WebSocket (JSON control messages + binary Opus audio) |
| **Who runs it** | The XiaoZhi open-source project maintainers |
| **Cost** | Free for personal users (uses Qwen real-time model) |

---

## What Model Is Actually Running?

The default model behind xiaozhi.me is:

| Component | Model/Service |
|---|---|
| **LLM (the brain)** | **Qwen 2.5** (通义千问) by Alibaba — specifically the real-time streaming variant |
| **ASR (speech-to-text)** | Likely Alibaba's Paraformer or a similar streaming ASR service |
| **TTS (text-to-speech)** | Likely Alibaba's CosyVoice or similar streaming TTS service |
| **Alternative LLM** | **DeepSeek V3** can be selected in the xiaozhi.me console |

> **Your device does NOT run any AI model.** The ESP32-S3 chip (240MHz, 8MB RAM) is powerful for a microcontroller but nowhere near capable of running a large language model. All AI processing happens in the cloud.

---

## Why Is It So Fast? — The 7 Speed Tricks

The near-instant response time is the result of **7 engineering optimizations** working together:

### Trick 1: Streaming Everything (No Waiting)

Traditional approach:
```
Record full sentence → Upload → Transcribe → Think → Generate full response → Convert to speech → Download → Play
Total: 3-5 seconds
```

XiaoZhi's approach:
```
Stream audio AS you speak → Transcribe IN REAL-TIME → Start thinking IMMEDIATELY → 
Stream speech back WHILE still generating → Play WHILE still receiving
Total: 200-500ms perceived latency
```

Nothing waits for anything else to finish. Every stage starts processing the moment it gets even partial input.

### Trick 2: OPUS Audio Codec (Tiny Data Packets)

Your voice is encoded with **OPUS** at 16kHz in **60ms frames** before being sent. OPUS is incredibly efficient:

| Raw audio | OPUS compressed |
|---|---|
| ~192 KB/s | ~3-6 KB/s |

This means each 60ms audio chunk is only ~20-40 bytes over the network. Even on a slow Wi-Fi connection, this is virtually instant.

### Trick 3: Persistent WebSocket Connection

Your device does NOT create a new HTTP connection for each interaction. Instead:

1. When you first talk, it opens a **WebSocket** — a persistent, always-open tunnel
2. This connection stays open for the entire conversation
3. Audio flows in both directions simultaneously (full-duplex)
4. No connection setup overhead (no TCP handshake, no TLS negotiation each time)

```
Traditional HTTP:  Connect → Send → Wait → Receive → Close  (each message)
WebSocket:         Connect once → Send/Receive freely ←→     (stays open)
```

### Trick 4: Binary Audio Protocol (Minimal Overhead)

Audio frames are sent as raw binary with a tiny 4-byte header:

```
┌──────────────────────────────────────────┐
│ Byte 0: Version (0x02)                   │
│ Byte 1: Type (0x00 = Opus)               │
│ Byte 2-3: Payload length                 │
│ Bytes 4+: Opus audio data               │
└──────────────────────────────────────────┘
```

That's just 4 bytes of overhead per audio frame. For comparison, a typical HTTP request header is 200-500 bytes.

### Trick 5: Streaming ASR (Hear While You Speak)

The server doesn't wait for you to finish talking. It processes your speech **as each 60ms audio chunk arrives**:

```
You say:     "What's ... the ... weath ... er ... today?"
Server sees: "What"  → "What's the" → "What's the weath" → "What's the weather today?"
```

By the time you finish your sentence, the server has already transcribed most of it and the LLM has started thinking.

### Trick 6: Streaming LLM Response (Think While Speaking)

Qwen 2.5 generates tokens one at a time. The system doesn't wait for the full response:

```
LLM generates: "The" → "weather" → "today" → "is" → "sunny" → "and" → "25°C"
TTS converts:  "The weather today" (already speaking this while LLM is still generating)
```

The first audio of the response starts playing **before the LLM has finished generating the complete answer**.

### Trick 7: Server-Side Echo Cancellation

While the device is playing the AI's response through the speaker, your microphone can still pick up that audio. The server runs **Acoustic Echo Cancellation (AEC)** to subtract the known playback signal from the microphone input. This enables:
- Full-duplex conversation (you can interrupt naturally)
- No "wait for it to finish speaking" delay

---

## Step-by-Step: What Happens When You Say "What Time Is It?"

Here's the complete timeline using your Spotpear ESP32-S3 device as the case study:

### Phase 0: Idle State (Before You Speak)
```
Device state: kDeviceStateIdle
Display: Round LCD showing emoji face + clock
LED: Breathing pattern
Audio: Microphone monitoring for wake word OR touch
WebSocket: Disconnected (saves power)
```

### Phase 1: Wake Up (0ms)
You either:
- **Touch** the round screen (CST816D detects touch release < 500ms)
- **Press** the boot button (GPIO 0)
- **Say the wake word** (if enabled, ESP-SR processes locally on the ESP32-S3)

```cpp
// This code runs on your device:
app.ToggleChatState();  // Transitions to Connecting state
```

### Phase 2: Connect to Server (~100-300ms)
```
Device → WebSocket connect to wss://xiaozhi.me
         Headers: Authorization, Device-Id, Client-Id
         
Device → Server: {
    "type": "hello",
    "version": 3,
    "features": { "mcp": true },
    "audio_params": {
        "format": "opus",
        "sample_rate": 16000,
        "channels": 1,
        "frame_duration": 60
    }
}

Server → Device: {
    "type": "hello",
    "session_id": "abc123",
    "audio_params": {
        "sample_rate": 24000  // Server sends back at 24kHz
    }
}
```

### Phase 3: MCP Tool Discovery (~50ms)
```
Server → Device: { "method": "initialize" }
Device → Server: { "result": { "capabilities": { "tools": {} } } }

Server → Device: { "method": "tools/list" }
Device → Server: {
    "result": {
        "tools": [
            { "name": "self.get_device_status", ... },
            { "name": "self.audio_speaker.set_volume", ... },
            { "name": "self.screen.set_brightness", ... },
            { "name": "self.camera.take_photo", ... }
        ]
    }
}
```

Now the server's LLM knows what your device can do.

### Phase 4: You Speak (~1-3 seconds)
```
Device state: kDeviceStateListening
Display: Listening animation

Your voice → ES8311 codec (I2S, 24kHz) → Downsampled to 16kHz →
OPUS encoder (60ms frames) → WebSocket binary packets → Server

Every 60ms, a packet like this is sent:
[0x02, 0x00, length_hi, length_lo, opus_data...]
```

Simultaneously, the server is running **streaming ASR** and seeing partial transcriptions.

### Phase 5: Server Processes (~200-500ms after you stop)
```
Server pipeline (all streaming):

1. ASR: "What time is it?" (already mostly transcribed while you spoke)
2. LLM (Qwen 2.5): Receives text + tool list → generates response
   - The LLM sees it doesn't need any MCP tools for this question
   - Starts generating: "It's currently 3:00 PM on March 4th, 2026"
3. TTS: Converts first few words → OPUS encode → stream back

Server → Device: { "type": "tts", "state": "start" }
Server → Device: [binary Opus audio: "It's currently..."]
Server → Device: [binary Opus audio: "3:00 PM..."]
Server → Device: { "type": "stt", "text": "What time is it?" }  // Transcription
Server → Device: [binary Opus audio: "on March 4th..."]
Server → Device: { "type": "tts", "state": "stop" }
```

### Phase 6: Device Plays Response
```
Device state: kDeviceStateSpeaking
Display: Shows AI's text response on the round LCD

Opus binary → OPUS decoder → ES8311 codec → Speaker (24kHz)

Status bar shows: Wi-Fi icon, battery %, volume
Chat text scrolls at bottom of round display
```

### Phase 7: Conversation Continues or Ends
```
If "auto" mode: Device goes back to Listening after TTS stops
If "manual" mode: Device goes to Idle, waits for next touch/button
After timeout: WebSocket closes, device enters power save
After longer timeout: Screen dims → deep sleep → GPIO 3 pulled low
```

---

## Complete Architecture Diagram (Your Specific Device)

```
┌─────────────────────────────────── Your Device ──────────────────────────────────┐
│                                                                                  │
│  ┌──────────────┐    ┌───────────────┐    ┌──────────────────┐                  │
│  │ Microphone   │───►│ ES8311 Codec  │───►│ OPUS Encoder     │──── Wi-Fi ────►  │
│  │              │    │ (I2C + I2S)   │    │ (16kHz, 60ms)    │                  │
│  └──────────────┘    │               │    └──────────────────┘                  │
│                      │               │                                           │
│  ┌──────────────┐    │               │    ┌──────────────────┐                  │
│  │ Speaker      │◄───│               │◄───│ OPUS Decoder     │◄─── Wi-Fi ◄──── │
│  │              │    │               │    │ (24kHz)          │                  │
│  └──────────────┘    └───────────────┘    └──────────────────┘                  │
│                                                                                  │
│  ┌──────────┐  ┌───────────┐  ┌──────┐  ┌──────────┐  ┌────────┐              │
│  │ GC9A01   │  │ CST816D   │  │ LED  │  │ Battery  │  │ Boot   │              │
│  │ Round LCD│  │ Touchpad  │  │GPIO48│  │ Monitor  │  │ Button │              │
│  │ 240x240  │  │           │  │      │  │ GPIO1/41 │  │ GPIO0  │              │
│  └──────────┘  └───────────┘  └──────┘  └──────────┘  └────────┘              │
│                                                                                  │
│  ┌─────────────────────────────────────────────────────────────────────┐        │
│  │ ESP32-S3 N16R8 (Dual-core 240MHz, 16MB Flash, 8MB PSRAM)          │        │
│  │                                                                     │        │
│  │  Application → McpServer → WebSocketProtocol → Wi-Fi               │        │
│  └─────────────────────────────────────────────────────────────────────┘        │
└──────────────────────────────────────────────────────────────────────────────────┘
                              │                    ▲
                              │   WebSocket        │
                              ▼   (wss://)         │
┌──────────────────────────────────────────────────────────────────────────────────┐
│                          xiaozhi.me Cloud Servers                                │
│                                                                                  │
│  ┌──────────────┐    ┌──────────────┐    ┌──────────────┐    ┌──────────────┐  │
│  │ WebSocket    │───►│ Streaming    │───►│ Qwen 2.5     │───►│ Streaming    │  │
│  │ Gateway      │    │ ASR          │    │ LLM          │    │ TTS          │  │
│  │              │    │              │    │              │    │              │  │
│  │ Receives     │    │ Speech →     │    │ Text →       │    │ Text →       │  │
│  │ Opus audio   │    │ Text         │    │ Response     │    │ Opus audio   │  │
│  │ Sends JSON   │    │ (Streaming)  │    │ (Streaming)  │    │ (Streaming)  │  │
│  └──────────────┘    └──────────────┘    └──────────────┘    └──────────────┘  │
│                                                │                                │
│                                          ┌─────┴─────┐                         │
│                                          │ MCP Client │                         │
│                                          │ (calls     │                         │
│                                          │ device     │                         │
│                                          │ tools)     │                         │
│                                          └───────────┘                         │
└──────────────────────────────────────────────────────────────────────────────────┘
```

---

## Latency Breakdown (Estimated)

| Step | Time | What Happens |
|---|---|---|
| Touch/Wake | ~10ms | CST816D touch detected, timer callback fires |
| WebSocket connect | ~100-300ms | TCP + TLS handshake to xiaozhi.me |
| Hello exchange | ~50ms | Session established, audio params negotiated |
| MCP init | ~50ms | Tool list exchanged |
| **Speaking** | **1-3s** | **Your speech duration (you control this)** |
| ASR processing | ~0ms extra | Already processed in real-time while you spoke |
| LLM first token | ~200-500ms | Time for Qwen to start generating |
| TTS first audio | ~100-200ms | First words converted to speech |
| **Total perceived delay** | **~300-700ms** | **From when you stop talking to when you hear the response** |

The key insight: **most of the "processing" has already happened by the time you stop speaking**, because streaming ASR has already transcribed your words. The server only needs to run the LLM and start generating TTS — and it starts playing TTS before the LLM finishes.

---

## Why This Architecture Is Smart

| Design Choice | Why It's Fast |
|---|---|
| **AI in the cloud, not on device** | Cloud GPUs are thousands of times faster than ESP32 |
| **Streaming ASR** | Transcription happens during speech, not after |
| **Streaming LLM** | Response generation starts immediately, token by token |
| **Streaming TTS** | Audio plays before full response is generated |
| **OPUS codec** | 30-50x compression → tiny network packets |
| **WebSocket** | Always-open connection, no reconnection overhead |
| **Binary protocol** | 4 bytes overhead vs 200+ bytes for HTTP headers |
| **Server-side AEC** | Enables full-duplex, natural conversation flow |
| **Edge wake word** | Wake word runs locally on ESP32, no network needed |

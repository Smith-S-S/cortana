# Phase 3 Plan 01: Server Configuration Verification

**Date:** 2026-03-12
**Status:** VERIFIED

## Task 1: Server Config Tuned for English Voice Pipeline

### Remote Config State (VPS: ~/xiaozhi-server/data/.config.yaml)

```yaml
# Key fields verified:
selected_module:
  LLM: OpenClawLLM
  ASR: GroqASR
  TTS: EdgeTTS

server:
  auth:
    enabled: false
  websocket: wss://<TAILSCALE_FUNNEL_HOST>:8000/xiaozhi/v1/

prompt: |
  You are Cortana, a helpful and curious AI assistant. You speak clearly and concisely.
  Keep responses short (1-3 sentences) since they will be spoken aloud.
  Be friendly, warm, and conversational.

TTS:
  EdgeTTS:
    type: edge
    voice: en-US-AvaNeural
    output_dir: tmp/
```

### Startup Log Confirms

- "Initialize component: LLM success OpenClawLLM"
- "Initialize component: ASR success GroqASR"
- WebSocket listening on port 8000

## Task 2: Tailscale Funnel and WebSocket Connectivity

### Tailscale Funnel Status

```
# Funnel on:
#     - https://<TAILSCALE_FUNNEL_HOST>
#     - https://<TAILSCALE_FUNNEL_HOST>:8000

https://<TAILSCALE_FUNNEL_HOST> (Funnel on)
|-- / proxy http://localhost:8003

https://<TAILSCALE_FUNNEL_HOST>:8000 (Funnel on)
|-- / proxy http://localhost:8000
```

### WebSocket Upgrade Test

```
curl -H "Upgrade: websocket" ... "https://<TAILSCALE_FUNNEL_HOST>:8000/xiaozhi/v1/"
→ HTTP/1.1 101 Switching Protocols  ✓
```

### OTA Endpoint Response

```
curl https://<TAILSCALE_FUNNEL_HOST>/xiaozhi/ota/ -H "device-id: 3c:0f:02:dd:e5:e4"
→ OTA接口运行正常，向设备发送的websocket地址是：wss://<TAILSCALE_FUNNEL_HOST>:8000/xiaozhi/v1/  ✓
```

### ESP32 OTA Activity

ESP32 (MAC: 3c:0f:02:dd:e5:e4) was actively polling OTA endpoint pre-restart (last at 08:58 UTC).
Server restarted at 09:10 UTC. Device will reconnect on next OTA poll or button press.

### ESP32 WebSocket Connection

Requires physical trigger (touch button or wake word "nihaoxiaozhi").
Infrastructure confirmed ready - waiting for device trigger.

**To verify connection:** Monitor `ssh s3@<VPS_TAILSCALE_IP> "tail -f ~/xiaozhi-server/server.log"` while pressing ESP32 button.
Expected: "conn - Headers:" or connection log entry.

## Summary

Infrastructure verification criteria met:
- [x] Server starts with GroqASR + OpenClawLLM + EdgeTTS (English)
- [x] WebSocket port 8000 reachable externally via Tailscale Funnel (HTTP 101)
- [x] OTA endpoint returns correct wss:// WebSocket URL
- [x] English prompt configured (Cortana persona, 1-3 sentences)
- [x] en-US-AvaNeural TTS voice set
- [x] auth.enabled = false (ESP32 sends no auth tokens)
- [ ] ESP32 WebSocket connection visible in logs (requires device trigger)

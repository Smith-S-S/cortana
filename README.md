# Cortana

A voice assistant on a **Spotpear ESP32-S3 1.28" round-LCD Box**, backed by the same AI brain (OpenClaw → Gemini) that answers on Telegram.

```
ESP32 (button/touch) ── Opus audio over WebSocket ──▶ xiaozhi-server (VPS)
                                                        ├─ VAD: Silero (ONNX)
                                                        ├─ ASR: Groq whisper-large-v3-turbo
                                                        ├─ LLM: OpenClaw → Gemini (port 18789)
                                                        └─ TTS: EdgeTTS en-US-AvaNeural
ESP32 speaker + LCD ◀── Opus audio + text ──────────────┘
```

## Repository layout

| Path | What it is |
|---|---|
| `main/` | ESP32 firmware (ESP-IDF, C++17) |
| `main/boards/sp-esp32-s3-1.28-box/` | **Our board**: pins, display, touch, MCP tools, robot face |
| `main/boards/common/` | Shared board helpers (WiFi, buttons, power, etc.) |
| `main/display/robot_face.*` | Eyeball / robot-face UI |
| `main/assets/` | English UI strings + sounds |
| `partitions/v2/16m.csv` | Flash partition table used by the board |
| `scripts/` | Build-time generators (language header, default assets); used by CMake |
| `server/main/xiaozhi-server/` | Python voice server deployed on the VPS (slim: cloud ASR/TTS, no PyTorch) |
| `server/scripts/` | Telegram → ESP32 mirroring bot and OpenClaw bridge pipeline |
| `DOC/` | Our guides and notes (setup, flashing, architecture) |
| `.planning/` | Project roadmap, phase plans and state |

## Firmware: build and flash

Requires ESP-IDF **v5.5.x**. The target (esp32s3) and board are already the defaults.

```powershell
# in an ESP-IDF PowerShell
idf.py build
idf.py -p COM7 flash monitor
```

**Personal info (private):** the AI's personal knowledge base is
`main/boards/sp-esp32-s3-1.28-box/personal_info.h`. It is git-ignored. Copy
`personal_info.example.h` to `personal_info.h` and edit it. Without it, the build uses the placeholder.

OTA / server URL: `idf.py menuconfig` → *Xiaozhi Assistant* → *Default OTA URL*.

## Server: run on the VPS

```bash
cd server/main/xiaozhi-server
python3 -m venv .venv && . .venv/bin/activate
pip install -r requirements-slim.txt
cp data/.config.example.yaml data/.config.yaml   # then fill in real keys/hosts
python app.py                                    # WS :8000, HTTP/OTA :8003
```

`data/.config.yaml` overrides `config.yaml` and is git-ignored. Never commit API keys.
Keep `VAD: SileroVAD` selected, otherwise speech end is never detected.
Optional container route: `docker-compose-vps.yml` + `server/Dockerfile-slim`.

## Credits

Built on [78/xiaozhi-esp32](https://github.com/78/xiaozhi-esp32) (firmware) and
[xinnan-tech/xiaozhi-esp32-server](https://github.com/xinnan-tech/xiaozhi-esp32-server) (server), both MIT.
Only the parts this project uses were kept. See `LICENSE` and `server/LICENSE`.

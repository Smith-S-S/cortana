# Project Status and Setup Guide

## 🌟 What we are trying to achieve
The objective is to connect custom hardware (**ESP32**) to a central AI brain (**OpenClaw** running on a VPS) to process physical voice commands. 

The data flow works like this:
1. Speak to the ESP32.
2. ESP32 sends the audio to our lightweight `xiaozhi-server` running on the VPS.
3. The server uses **Groq** to quickly convert speech to text (ASR).
4. The server forwards that text to **OpenClaw** (using Gemini) for a smart response (LLM).
5. OpenClaw replies with text, which the server converts to speech using **EdgeTTS** (TTS).
6. The server streams the audio reply back to the ESP32 speaker.

---

## ✅ What we have done (Our Successes)
We have made massive progress and knocked out the hardest technical blockers:

1. **Created a "Slim" Server Build:** 
   - The original `xiaozhi-server` code was massive (~12.6GB in Docker).
   - We stripped this down to a sleek **~1.17GB** setup that relies entirely on fast cloud APIs (Groq, Edge, OpenClaw) and a lightweight local audio detector (Silero default ONNX runtime, removing PyTorch).
2. **Integrated OpenClaw:**
   - Backed up OpenClaw data (`/home/s3/openclaw-backup-pre-update.tar.gz`) to prevent data loss.
   - Upgraded OpenClaw from `v2026.3.2` to the latest **`v2026.3.8`**.
   - Reverse-engineered the OpenClaw source code to find the exact configuration key to activate the OpenAI-compatible bridge (`gateway.http.endpoints.chatCompletions.enabled`).
   - Verified via `curl` that OpenClaw actively replies to LLM requests on port `18789`.
3. **VPS Configuration & Dependencies:**
   - Created `.config.vps.yaml` containing the customized server configuration.
   - Installed system audio libraries (`libopus0`, `ffmpeg`) onto the VPS using the `s3` user's sudo access.
   - Transferred the stripped-down Xiaozhi python code, created a Python virtual environment, and successfully installed the 57 pip dependencies.

---

## 📍 Our Current Position
We are exactly at the point of turning the server on via the VPS. 
Previously, attempting to start `app.py` on the VPS crashed because only part of the codebase was uploaded. The missing folders (`config/` and `core/utils/`) are currently being uploaded so the server can run successfully.

---

## 🚀 What we still need to accomplish (Remaining Steps)

1. **Start the Xiaozhi Server (Immediate Next Step):** Finish uploading the missing folders, run `app.py` on the VPS, and verify the server stays online without errors.
2. **Flash the ESP32:** Update the ESP32 C++ code, specifically changing the `websocket` target to point to the VPS Public IP (`ws://<VPS_PUBLIC_IP>:8000/xiaozhi/v1/`), then build and flash the device connected on COM7.
3. **End-to-End Voice Test:** Speak into the ESP32 and watch the VPS console logs to verify the audio is passing through Groq -> OpenClaw -> EdgeTTS and playing back flawlessly.

---

## 🔑 Key Configurations and Details

### API Information
- **Groq API Key (ASR):** `<GROQ_API_KEY>`
- **OpenClaw (Gemini via API) Details:**
  - Token/Auth: `7e7840e395a9df1b370ecf5db4f883038dc3b12fd36a572b`
  - URL: `http://127.0.0.1:18789/v1`
  - Model Name: `google/gemini-3-flash`

### VPS Access Instructions
- **IP Address:** `<VPS_PUBLIC_IP>` (Public), `<VPS_TAILSCALE_IP>` (Tailscale)
- **Primary User Access (Tailscale):**
  - Command: `ssh s3@<VPS_TAILSCALE_IP>`
  - Password: `<redacted>` (Used for `sudo` commands as well)
- **Root Access:**
  - Command: `ssh root@<VPS_PUBLIC_IP>`

### Docker Testing Configuration
For local testing, we created a streamlined Docker configuration using the `docker-compose-vps.yml` and `Dockerfile-slim`. This setup mounts the local directory as a volume for easy editing and uses the optimized dependencies to keep the image size small (~1.17GB).

Run the local testing container with:
```bash
docker-compose -f docker-compose-vps.yml up --build
```

### ESP32 Flashing Instructions (COM7)
The ESP32 is currently connected to **COM7**. Before flashing, ensure the firmware is updated to point to the VPS WebSocket address:
`ws://<VPS_PUBLIC_IP>:8000/xiaozhi/v1/`

To build and flash the ESP32, use the ESP-IDF tools (or PlatformIO, depending on your environment):
```bash
# Example ESP-IDF commands
idf.py build
idf.py -p COM7 flash monitor
```
*(Ensure all necessary dependencies and configuration files for the ESP32 project are correctly set up before running the build command.)*

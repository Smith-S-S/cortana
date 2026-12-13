# Step-by-Step Local Deployment Guide

This guide will help you set up your own **Xiaozhi AI Server** on your local computer and connect your ESP32 device to it. This allows for maximum privacy and the ability to use local AI models.

---

## Prerequisites
- **Hardware:** A PC or Mac (Running Windows, macOS, or Linux).
- **Docker:** Installed and running (Download [Docker Desktop](https://www.docker.com/products/docker-desktop/)).
- **Wi-Fi:** Your computer and your ESP32 MUST be on the same Wi-Fi network.

---

## Phase 1: Server Setup (Your Computer)

We will use Docker to run the server. This is the simplest method and avoids complex environment setup.

### 1. Create a Project Directory
Open your terminal (PowerShell or Command Prompt) and run:
```bash
mkdir xiaozhi-local
cd xiaozhi-local
```

### 2. Create the Configuration File
Create a file named `docker-compose.yml` in that folder and paste the following:

```yaml
version: '3.8'
services:
  xiaozhi-server:
    image: ghcr.io/xinnan-tech/xiaozhi-esp32-server:latest
    container_name: xiaozhi-server
    restart: always
    ports:
      - "8000:8000" # WebSocket Port
      - "8003:8003" # HTTP/OTA Port
    volumes:
      - ./data:/opt/xiaozhi-esp32-server/data
    environment:
      - TZ=Asia/Shanghai
```

### 3. Start the Server
In the same terminal, run:
```bash
docker-compose up -d
```
The server is now running! 
- **WebSocket:** `ws://YOUR_COMPUTER_IP:8000/xiaozhi/v1/`
- **OTA/Config:** `http://YOUR_COMPUTER_IP:8003/xiaozhi/ota/`

*(To find your computer's IP: run `ipconfig` on Windows or `ifconfig` on Mac/Linux.)*

---

## Phase 2: Client Setup (Your ESP32)

By default, your ESP32 tries to talk to the official Xiaomi servers. You need to change one setting in the code to point it to your computer.

### 1. Modify the Firmware Code
Open your ESP32 project in your IDE and navigate to:
`main/ota.cc`

Find the function `GetCheckVersionUrl()` (around line 46). Change it so it returns **your computer's IP address**:

```cpp
// Change this:
std::string Ota::GetCheckVersionUrl() {
    Settings settings("wifi", false);
    std::string url = settings.GetString("ota_url");
    if (url.empty()) {
        url = CONFIG_OTA_URL; // This currently points to official servers
    }
    return url;
}

// To this (Replace 192.168.1.5 with your computer's IP):
std::string Ota::GetCheckVersionUrl() {
    return "http://192.168.1.5:8003/xiaozhi/ota/"; 
}
```

### 2. Flash the Device
Compile and upload the modified code to your ESP32.

---

## Phase 3: Testing the Connection

1.  **Monitor Logs:** Open a terminal on your computer and watch the server logs:
    ```bash
    docker logs -f xiaozhi-server
    ```
2.  **Reboot ESP32:** Turn your device off and on.
3.  **Check for Success:** 
    - You should see a message in the logs like: `OTA Request Device ID: 11:22:33...`
    - The server will respond with the WebSocket URL.
    - Your ESP32 should show "Connected" or play its "Success" sound.

---

## Success!
Your device is now talking to your local server. You can now modify the `data/config.yaml` file on your computer to change the AI's personality, switch to local models (like Ollama), or add custom tools!

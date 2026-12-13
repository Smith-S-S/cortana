# Customization Guide — Spotpear ESP32-S3 1.28" Round LCD (DeepSeek/XiaoZhi)

## Your Device at a Glance

| Spec | Value |
|---|---|
| **Board ID** | `sp-esp32-s3-1.28-box` (Spotpear ESP32-S3-1.28-BOX) |
| **Chip** | ESP32-S3-N16R8 (16MB Flash, 8MB PSRAM) |
| **Display** | GC9A01 240×240 Round LCD (SPI) |
| **Touch** | CST816D capacitive touch (I2C) |
| **Audio** | ES8311 codec (I2S + I2C) |
| **LED** | Single LED on GPIO 48 |
| **Battery** | ADC monitoring on GPIO 1, charging detect GPIO 41 |
| **Ports** | USB Type-C (power + data), SD card slot |
| **Backlight** | PWM on GPIO 42 |

---

## Question 1: Should I Use This Existing Code?

**Yes — this is the correct codebase.** Your device (`sp-esp32-s3-1.28-box`) is already fully supported in this repository. The board configuration lives at:

```
main/boards/sp-esp32-s3-1.28-box/
├── config.h                    ← Hardware pin definitions
├── config.json                 ← Build configuration
├── power_manager.h             ← Battery/charging logic
└── sp-esp32-s3-1.28-box.cc    ← Board initialization class
```

You do **NOT** need a different codebase. All customizations happen inside this repo.

---

## Question 2: Complete Setup Guide (Start to Finish)

### Step 1: Install ESP-IDF (One-Time Setup)

**Download and install ESP-IDF v5.5.2 or newer** (required by this project):

1. Go to: https://docs.espressif.com/projects/esp-idf/en/latest/esp32s3/get-started/windows-setup.html
2. Download the **ESP-IDF Tools Installer** for Windows
3. During installation, select **ESP-IDF v5.5.2** or later
4. After install, you'll have an **ESP-IDF PowerShell** shortcut — always use this for building

### Step 2: Install VSCode + ESP-IDF Plugin

1. Install **VSCode** (or Cursor) from https://code.visualstudio.com
2. Open VSCode → Extensions → Search **"ESP-IDF"** → Install the Espressif IDF extension
3. In the extension settings, point it to your ESP-IDF installation

### Step 3: Configure the Project for Your Board

Open **ESP-IDF PowerShell** and navigate to the project:

```powershell
cd "c:\Users\User\Documents\code base\cortana\xiaozhi-esp32"
```

Set the target chip:

```powershell
idf.py set-target esp32s3
```

Open the configuration menu:

```powershell
idf.py menuconfig
```

Navigate to these settings:

| Menu Path | Setting |
|---|---|
| `Xiaozhi Assistant → Board Type` | **Spotpear ESP32-S3-1.28-BOX** |
| `Xiaozhi Assistant → Language` | Select your preferred language (e.g., English) |
| `Xiaozhi Assistant → Wake Word` | Choose: Disabled, Wakenet with AFE, or Custom |

Press `S` to save, then `Q` to quit.

### Step 4: Build the Firmware

```powershell
idf.py build
```

> **First build takes 10-20 minutes.** Subsequent builds are much faster (incremental).

### Step 5: Flash to Your Device

1. Connect your device via USB-C to your PC
2. Find the COM port: Open **Device Manager** → Ports → look for `USB-SERIAL` or `CP210x` or `CH340`
3. Flash:

```powershell
idf.py -p COM3 flash
```

Replace `COM3` with your actual port.

### Step 6: Monitor Serial Output

To see logs and debug output in real-time:

```powershell
idf.py -p COM3 monitor
```

Press `Ctrl+]` to exit monitor.

### Step 7: Combine Flash + Monitor

```powershell
idf.py -p COM3 flash monitor
```

This builds, flashes, and immediately shows serial output.

---

## Question 3: How to Customize & See Changes on the Device

### The Development Cycle

Every time you make a code change, the cycle is:

```
Edit code → idf.py build → idf.py -p COM3 flash monitor → See changes on device
```

Or as a single command:

```powershell
idf.py -p COM3 flash monitor
```

### What Can You Customize?

---

### A. Add Custom MCP Tools (Voice-Controlled Actions)

MCP tools let you tell the AI to control your device. The AI sees a list of available "tools" and calls them based on voice commands.

**Edit the board file** at `main/boards/sp-esp32-s3-1.28-box/sp-esp32-s3-1.28-box.cc`:

Add an `InitializeTools()` method inside the `Spotpear_ESP32_S3_1_28_BOX` class, and call it from the constructor:

```cpp
// Add this method inside the class (private section):
void InitializeTools() {
    auto& mcp_server = McpServer::GetInstance();

    // Example: Let AI control the LED
    mcp_server.AddTool("self.led.turn_on",
        "Turn on the LED light on the device",
        PropertyList(),
        [this](const PropertyList&) -> ReturnValue {
            auto led = GetLed();
            if (led) led->TurnOn();
            return true;
        });

    mcp_server.AddTool("self.led.turn_off",
        "Turn off the LED light on the device",
        PropertyList(),
        [this](const PropertyList&) -> ReturnValue {
            auto led = GetLed();
            if (led) led->TurnOff();
            return true;
        });

    // Example: Get battery status via voice
    mcp_server.AddTool("self.battery.get_level",
        "Get the current battery level percentage",
        PropertyList(),
        [this](const PropertyList&) -> ReturnValue {
            int level = 0;
            bool charging = false, discharging = false;
            GetBatteryLevel(level, charging, discharging);
            std::string result = "Battery: " + std::to_string(level) + "%";
            if (charging) result += " (Charging)";
            return result;
        });
}
```

Then call `InitializeTools();` at the end of the constructor:

```cpp
Spotpear_ESP32_S3_1_28_BOX() : boot_button_(BOOT_BUTTON_GPIO) {
    // ... existing initialization code ...
    InitializePowerSaveTimer();
    InitializePowerManager();
    InitializeTools();  // ← Add this line
}
```

Don't forget to add the header at the top of the file:

```cpp
#include "mcp_server.h"  // ← Add this if not already present
```

**Build and flash** → Now you can say "turn on the LED" and the AI will call your tool.

---

### B. Change the Display Status Bar Padding

Your board uses a round display, so it has custom padding. You can modify this in the `CustomLcdDisplay::SetupUI()` method:

```cpp
virtual void SetupUI() override {
    SpiLcdDisplay::SetupUI();
    DisplayLockGuard lock(this);
    // Adjust these values to change how the status bar looks on the round screen
    lv_obj_set_style_pad_left(status_bar_, LV_HOR_RES * 0.33, 0);   // Left padding
    lv_obj_set_style_pad_right(status_bar_, LV_HOR_RES * 0.33, 0);  // Right padding
}
```

---

### C. Change Touch Behavior

In the `touchpad_timer_callback` function, you can modify what the touch does:

```cpp
// Current default: short tap = toggle chat (start/stop talking)
// You could add: long press = enter Wi-Fi config mode
if (touch_duration >= TOUCH_THRESHOLD_MS) {
    // Long press action
    board->EnterWifiConfigMode();
} else {
    // Short tap action
    app.ToggleChatState();
}
```

---

### D. Change Power Save / Sleep Behavior

In `InitializePowerSaveTimer()`, modify the timing:

```cpp
// Parameters: screen_dim_seconds, sleep_seconds, shutdown_seconds
power_save_timer_ = new PowerSaveTimer(-1, 60, 290);
//                                      ↑    ↑    ↑
//                          dim: off  sleep:60s  shutdown:290s
```

---

### E. Change Language

Re-run menuconfig:

```powershell
idf.py menuconfig
```

Navigate to `Xiaozhi Assistant → Language` → select your language → Save → Rebuild.

---

### F. Change Wake Word

In menuconfig, go to `Xiaozhi Assistant → Wake Word Implementation Type`:
- **Wakenet model with AFE** — Uses built-in wake words (e.g., "Hi, Lexin")
- **Multinet model (Custom Wake Word)** — Define your own pinyin-based wake word
- **Disabled** — No wake word, button/touch only

For custom wake words, set:
- `Custom Wake Word` = pinyin string (e.g., `"xiao tu dou"`)
- `Custom Wake Word Display` = display text (e.g., `"小土豆"`)

---

## Running a Local Server (Instead of xiaozhi.me)

**Yes, you can run entirely locally.** The community provides open-source server implementations:

### Option 1: Python Server (Easiest)

```bash
git clone https://github.com/xinnan-tech/xiaozhi-esp32-server.git
cd xiaozhi-esp32-server
pip install -r requirements.txt
# Follow the README for configuration (set your LLM API key, TTS service, etc.)
python main.py
```

### Option 2: Java Server

```bash
git clone https://github.com/joey-zhou/xiaozhi-esp32-server-java.git
```

### Option 3: Go Server

```bash
git clone https://github.com/AnimeAIChat/xiaozhi-server-go.git
```

### Pointing Your Device to the Local Server

After setting up a local server, you need to configure the ESP32 firmware to connect to it instead of `xiaozhi.me`. This is done by changing the WebSocket URL in your firmware settings or NVS storage. Check the local server README for the specific endpoint URL format (typically `ws://YOUR_PC_IP:8000/ws`).

> **Important:** The local server needs to implement: WebSocket endpoint, ASR (speech-to-text), LLM integration (e.g., OpenAI API, Ollama, etc.), TTS (text-to-speech), and MCP client logic. The referenced server projects handle all of this.

---

## Quick Reference: Build Commands

| Action | Command |
|---|---|
| Set target | `idf.py set-target esp32s3` |
| Configure | `idf.py menuconfig` |
| Build | `idf.py build` |
| Flash | `idf.py -p COM3 flash` |
| Monitor | `idf.py -p COM3 monitor` |
| Build + Flash + Monitor | `idf.py -p COM3 flash monitor` |
| Clean build | `idf.py fullclean` |
| Automated build | `python scripts/release.py sp-esp32-s3-1.28-box` |

---

## File Map: What to Edit for What

| I want to... | Edit this file |
|---|---|
| Add voice-controlled actions (MCP tools) | `main/boards/sp-esp32-s3-1.28-box/sp-esp32-s3-1.28-box.cc` |
| Change GPIO pin assignments | `main/boards/sp-esp32-s3-1.28-box/config.h` |
| Modify display layout/UI | `main/boards/sp-esp32-s3-1.28-box/sp-esp32-s3-1.28-box.cc` → `CustomLcdDisplay` |
| Change touch behavior | `main/boards/sp-esp32-s3-1.28-box/sp-esp32-s3-1.28-box.cc` → `touchpad_timer_callback` |
| Change power/sleep settings | `main/boards/sp-esp32-s3-1.28-box/sp-esp32-s3-1.28-box.cc` → `InitializePowerSaveTimer` |
| Modify battery logic | `main/boards/sp-esp32-s3-1.28-box/power_manager.h` |
| Change audio processing | `main/audio/audio_service.cc` |
| Add a new communication protocol | `main/protocols/` |
| Modify the MCP server core | `main/mcp_server.cc` |
| Change app startup behavior | `main/application.cc` |
| Change language/wakword/display style | `idf.py menuconfig` |

---

## Troubleshooting

| Problem | Solution |
|---|---|
| **COM port not found** | Install CP210x or CH340 USB driver for your board |
| **Build error: ESP-IDF version** | Ensure ESP-IDF ≥ 5.5.2 is installed |
| **Touch not working** | CST816D may be absent on non-touch variant; board handles this gracefully |
| **No sound** | Check serial monitor for ES8311 errors; verify PA pin (GPIO 46) |
| **Can't connect Wi-Fi after flash** | Press boot button during startup to enter Wi-Fi config mode |
| **Changes not visible** | Make sure you ran `idf.py flash` after building |
| **Incremental build broken** | Run `idf.py fullclean` then rebuild |

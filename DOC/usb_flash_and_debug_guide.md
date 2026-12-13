# USB Flash & Debug Guide (Simple Version)

Board: **Spotpear ESP32-S3 1.28" Box** (`sp-esp32-s3-1.28-box`)
Laptop: **Windows 11**

---

## 0. First: "It asks for Wi-Fi" is NORMAL

When the board turns on with no saved Wi-Fi, it starts its own hotspot (`Xiaozhi-XXXX`) and shows
"connect to Wi-Fi" on the screen. **This does not stop USB programming.** The firmware is just running.
You can still flash new code over USB at any time.

> USB = used for **programming + reading logs**.
> Wi-Fi = used by the device **to talk to the server**. They are separate.

---

## 1. What you need

| Item | Note |
|---|---|
| USB-C cable | Must be a **data** cable. Many cheap cables are charge-only and will NOT work. |
| ESP-IDF v5.4+ | Install with the official Windows installer: https://dl.espressif.com/dl/esp-idf/ |
| This repo | `C:\Users\User\Documents\code_base\cortana\xiaozhi-esp32` |

---

## 2. Check the laptop sees the board

1. Plug the board into the laptop.
2. Open **Device Manager** (Win + X → Device Manager).
3. Look under **Ports (COM & LPT)**.

| You see | Meaning | Do this |
|---|---|---|
| `USB Serial Device (COM5)` or `USB JTAG/serial debug unit` | ✅ Working | Note the COM number |
| `CH340` / `CP210x` with yellow ⚠️ | Driver missing | Install CH340 or CP210x driver, replug |
| Nothing appears at all | Bad cable or wrong port | Try another cable, another USB port |
| Appears then disappears again and again | Board is rebooting / crashing | Put it in **download mode** (step 3) |

---

## 3. Download mode (only if flashing fails)

If flashing says `Failed to connect` or the COM port keeps vanishing:

1. Hold the **BOOT** button (GPIO0).
2. While holding, press and release **RESET** (or unplug and re-plug USB).
3. Release **BOOT**.

The screen stays blank — that is correct. The chip is now waiting for new code.
After flashing, press **RESET** once to start normally.

---

## 4. Build and flash (copy-paste)

Open **"ESP-IDF 5.x PowerShell"** from the Start menu (NOT a normal PowerShell), then:

```powershell
cd C:\Users\User\Documents\code_base\cortana\xiaozhi-esp32

# One time only
idf.py set-target esp32s3

# Pick the board (one time only):
# Xiaozhi Assistant -> Board Type -> sp-esp32-s3-1.28-box
idf.py menuconfig

# Build + flash + show logs  (change COM5 to your port)
idf.py -p COM5 build flash monitor
```

Exit the log monitor with **Ctrl + ]**.

---

## 5. After flashing: give it Wi-Fi

1. Board shows hotspot name `Xiaozhi-XXXX`.
2. Connect your **phone** to that hotspot.
3. A page opens (or go to `http://192.168.4.1`).
4. Choose your home Wi-Fi, type the password, save.
5. Board restarts and connects to the server.

---

## 6. Debugging (read the logs)

Just watch the logs — no flashing needed:

```powershell
idf.py -p COM5 monitor
```

What to look for:

| Log line contains | Meaning |
|---|---|
| `wifi: connected` / `got ip` | Wi-Fi OK |
| `WifiConfigurationAp` | No Wi-Fi saved → it is in hotspot mode |
| `WebSocket` / `Connected to` | Server connection OK |
| `Guru Meditation` / `abort()` / `Backtrace` | Crash → copy the full text and share it |
| `Brownout detector` | Not enough power → better cable / different USB port |

---

## 7. Quick fixes

| Problem | Fix |
|---|---|
| `idf.py` not found | Use the **ESP-IDF PowerShell** shortcut |
| `Failed to connect to ESP32` | Do **download mode** (step 3) |
| `Access denied` / port busy | Close Arduino IDE, other serial monitors, other terminals |
| Wrong Wi-Fi saved / want to reset | `idf.py -p COM5 erase-flash` then flash again |
| Flashed but screen black | Press **RESET**; check board type in `menuconfig` |

---

## Summary: the 3 commands you need

```powershell
idf.py set-target esp32s3          # once
idf.py menuconfig                  # once (choose board)
idf.py -p COM5 build flash monitor # every time you change code
```

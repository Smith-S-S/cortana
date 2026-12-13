# 🧠 Understanding the Spotpear 1.28" Box Code
### (A Python Developer's Guide to this 500-Line Codebase)

Don't let the 500 lines scare you! Most of it is just "Setup Talk" for the hardware. In Python, a library like `RPi.GPIO` hides this in the background, but in ESP32 (C++), we explicitly tell every component how to behave.

---

## 📖 Jargon Buster (Layman's Terms)

| Term | Layman Explanation |
| :--- | :--- |
| **GPIO** | "General Purpose Pins" – The physical tiny holes where wires connect. |
| **I2C** | A "Two-Wire Telephone" – Multiple chips (Touch, Speaker) talk on the same two wires. |
| **SPI** | A "Firehose" – Used for high-speed data like Video/Display. |
| **ADC** | "Analog to Digital" – How the chip "measures" your battery juice (voltage). |
| **RTC** | "Real-Time Clock" – A tiny part of the brain that stays awake even when the chip "sleeps." |
| **I2S** | "Integrated Inter-IC Sound" – Specifically for high-quality audio signals. |

---

## 🗺️ The "Master Flow" (Top to Bottom)

The code basically follows a **"Setup -> Loop -> React"** pattern.

```mermaid
graph TD
    A[Start: Board Constructor] -->|1. Build Communication Lines| B[Initialize I2C & SPI]
    B -->|2. Setup Hardware| C[Init Display, Touch, Audio]
    C -->|3. Smart Logic| D[Init Battery & Sleep Timers]
    D -->|4. Loop in Background| E[Touch Scanning Loop every 10ms]
    E -->|Event: Finger Tap| F[App: Toggle Talking/Listening]
    E -->|Event: Charging| G[Power: Disable Auto-Sleep]
```

---

## 🏗️ The 4 Mental "Buckets" of this File

Instead of reading 500 lines linearly, think of them as 4 distinct workers:

### 1. The Touch Worker (`Cst816d`)
- **Lines ~37-105**: 
- **What it does**: Every 10ms, it asks the touch chip, "Is a finger there? Where is it?"
- **Python Equivalent**: Like an `if input(TOUCH_PIN):` inside a loop.

### 2. The Display Tailor (`CustomLcdDisplay`)
- **Lines ~107-127**: 
- **What it does**: Adds "padding" to the UI. Since your screen is **round**, it pushes the text to the middle so it doesn't get cut off.
- **Python Equivalent**: Like setting `padding: 20px` in CSS.

### 3. The Power Guard (`InitializePowerSaveTimer`)
- **Lines ~141-180**: 
- **What it does**: Checks the clock. "Have you touched me in 60 seconds? No? I'm dimming the screen to save battery."
- **Python Equivalent**: Like the screen-lock timer on your phone.

### 4. The Master Architect (`Spotpear_ESP32_S3_1_28_BOX`)
- **Lines ~129-485**:
- **What it does**: This is the big boss. It creates the workers above and tells them which **GPIO pins** to use.
- **Python Equivalent**: The main `if __name__ == "__main__":` part of your script.

---

## 🐍 Python Example vs. This C++ Code

If we wrote a "Simple" version of this hardware in Python, it would look like this:

```python
# MOCK PYTHON VERSION OF THE BOOT PROCESS
def main_setup():
    # Setup SPI for the LCD
    screen = LCD(pins=[4, 2, 5, 47])
    screen.add_padding(side="round")
    
    # Setup I2C for the Touch Screen
    touch = TouchSensor(addr=0x15)
    
    while True:
        # The 'Loop' that runs in the background
        state = touch.get_data()
        if state.is_pressed:
            toggle_voice_assistant()
        
        # Check battery
        battery_level = check_adc(pin=1)
        print(f"Battery at: {battery_level}%")
        
        wait(0.01) # Wait 10ms
```

## 🚀 How to Approach a File Like This
1.  **Ignore the Includes**: The stuff at the top is just importing libraries.
2.  **Look for PIN numbers**: `GPIO_NUM_...` tells you which physical wire is being controlled.
3.  **Find the `Initialize` functions**: These tell you the "order" of operations.
4.  **Find the `Constructor` (Line ~385)**: This is the **actual start point** of the logic!

<br><br><br>

***


# ESP32-S3 Board Setup Guide: Spotpear 1.54-inch

## Step 1: Open the Settings Map

In your ESP-IDF terminal, run:

```bash
idf.py menuconfig
```

---

## Step 2: Navigate to the Board Selection

A blue screen will appear. Follow these steps carefully:

1. If you are on any sub-menu screen, press **Esc** (once or twice) to return to the **Top-level menu** (you'll see a long list of categories like *Bootloader config*, *Security features*, etc.).
2. Use the **Down Arrow** key to find **Xiaozhi Assistant** (usually near the bottom).
3. Press **Enter** to go inside that menu.
4. Press **Enter** again on **Board Type**.
5. Scroll down the list, find **Spotpear ESP32-S3-1.54-MUMA**, and press **Spacebar** to select it.

> **Note:** You don't need to change anything else on the settings screens. The project already has all other technical options set correctly by default.

---

## Step 3: Save and Exit

1. Press **S** to Save.
2. Press **Enter** to confirm.
3. Press **Q** (or **Esc** repeatedly) to Quit until you are back at the command prompt.

---

## Step 4: Full Clean (Crucial!)

Since you are changing the entire hardware configuration, wipe any old "1.28-inch" build files to avoid conflicts:

```bash
idf.py fullclean
```

---

## Step 5: Build and Flash

Run the following commands in order:

```bash
# 1. Build the firmware for the 1.54-inch board
idf.py build

# 2. Flash the firmware and open the monitor
idf.py -p COM7 flash monitor
```

---

## Quick Navigation Summary

| Situation | Action |
|---|---|
| Stuck on a sub-menu screen | Press **Esc** to go back |
| Looking for Board Type | Go to **Xiaozhi Assistant → Board Type** |
| Selecting your board | Scroll to your model, press **Spacebar** |
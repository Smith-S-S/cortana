# Example 1: Voice-Controlled Timer with LCD Feedback

In this first small project, we will create a **voice-controlled timer**. 

**Goal**: When you say "set a timer for 10 seconds," the device will:
1. Show a countdown (10, 9, 8...) on the LCD screen.
2. Play a "success" tone (ting ting) when the time is up.

---

## Step 0: Prerequisites & Preparation

Before we write any code, we must ensure your computer is ready to talk to the ESP32.

### 0.1 Software Setup
1. **Visual Studio Code (VSCode)**: Install it if you haven't already.
2. **ESP-IDF Tools**: You need the Espressif development kit (v5.5.2 or later). 
   - Download the **Windows Installer** from the [official site](https://docs.espressif.com/projects/esp-idf/en/latest/esp32s3/get-started/windows-setup.html).
   - Once installed, you will have an **ESP-IDF PowerShell** shortcut on your desktop. **Always use this** for all commands.

### 0.2 Hardware Connection
1. **Wait for Wi-Fi**: Ensure your device is already plugged into power and connected to your Wi-Fi (it should show a clock or an emoji face).
2. **Plug into Computer**:
   - Use a high-quality **USB-C data cable**.
   - Plug one end into the ESP32 device's USB-C port.
   - Plug the other end into your computer's USB port.
3. **Verify the Port**:
   - Right-click the **Start Button** → **Device Manager**.
   - Look under **Ports (COM & LPT)**.
   - You should see something like `USB-SERIAL (COM3)` or `Silicon Labs CP210x (COM3)`. 
   - **Note your COM number** (e.g., COM3, COM5). You will need this later.

### 0.3 Initializing the Workspace
Open your **ESP-IDF PowerShell** and navigate to your project folder:
```powershell
cd "c:\Users\User\Documents\code base\cortana\xiaozhi-esp32"
```

Set the target chip for your hardware (the S3 chip):
```powershell
idf.py set-target esp32s3
```

Select your board model so the code knows which pins to use:
```powershell
idf.py menuconfig
```
- Go to `Xiaozhi Assistant → Board Type`.
- Select **Spotpear ESP32-S3-1.28-BOX**.
- Press `S` to save and `Q` to quit.

---

## Step 1: The Code Changes

We need to modify the board file for your specific device.

**File to Edit**: `main/boards/sp-esp32-s3-1.28-box/sp-esp32-s3-1.28-box.cc`

### 1.1 Add Timer Members to the Class

Scroll down to the `Spotpear_ESP32_S3_1_28_BOX` class (around line 500) and add these private members at the bottom of the class:

```cpp
private:
    Button boot_button_;
    esp_timer_handle_t timer_handle_ = nullptr; // For the countdown logic
    int timer_seconds_ = 0;                     // Remaining seconds
```

### 1.2 Add the Timer Functionality

Add this method into the `Spotpear_ESP32_S3_1_28_BOX` class. This handles the actual counting down, screen updates, and sound playback.

```cpp
void StartTimer(int seconds) {
    timer_seconds_ = seconds;

    // Remove existing timer if one is running
    if (timer_handle_ != nullptr) {
        esp_timer_stop(timer_handle_);
        esp_timer_delete(timer_handle_);
    }

    // Define the timer callback (what happens every second)
    const esp_timer_create_args_t timer_args = {
        .callback = [](void* arg) {
            auto* board = static_cast<Spotpear_ESP32_S3_1_28_BOX*>(arg);
            if (board->timer_seconds_ > 0) {
                // Update the screen every second
                std::string msg = "Timer: " + std::to_string(board->timer_seconds_) + "s";
                board->GetDisplay()->ShowNotification(msg.c_str(), 1500);
                board->timer_seconds_--;
            } else {
                // Time's up! Play sound and stop timer
                board->GetDisplay()->ShowNotification("Time's Up! 🎉", 3000);
                Application::GetInstance().PlaySound("success.ogg");
                esp_timer_stop(board->timer_handle_);
            }
        },
        .arg = this,
        .name = "voice_timer"
    };

    esp_timer_create(&timer_args, &timer_handle_);
    esp_timer_start_periodic(timer_handle_, 1000000); // 1,000,000us = 1 second
}
```

### 1.3 Register the Voice Command (MCP Tool)

Inside the `Spotpear_ESP32_S3_1_28_BOX` constructor, add the logic to let the AI know about the "timer" tool:

```cpp
// Inside the constructor, near the end:
auto& mcp_server = McpServer::GetInstance();
mcp_server.AddTool("self.timer.start", "Start a countdown timer",
    PropertyList({
        {"duration", "The duration of the timer in seconds", "number", true}
    }),
    [this](const PropertyList& args) -> ReturnValue {
        int duration = (int)args.at("duration").get<double>();
        this->StartTimer(duration);
        return true; // Tell the AI the command was successful
    });
```

---

## Step 2: Testing

### 2.1 Build the Code
Open your **ESP-IDF PowerShell** and run:
```powershell
idf.py build
```
Wait for it to finish. If you see "Project build complete," your code is correct.

### 2.2 Flash to ESP32
Connect your device and run:
```powershell
idf.py -p COM3 flash monitor
```
*(Replace `COM3` with your actual port)*

---

## Step 3: Running the Project

1. **Start the Device**: Wait for the "Connected" message on the screen.
2. **Give the Command**: 
   - Tap the screen (or use the wake word if enabled).
   - Say: **"Set a timer for 5 seconds."**
3. **Observation**:
   - The AI will respond: "Okay, starting a 5-second timer."
   - The screen will show **"Timer: 5s"**, then **"Timer: 4s"**...
   - At 0, the screen shows **"Time's Up! 🎉"** and the device plays the **"ting ting"** success sound!

---

## Why This Works

1. **MCP Protocol**: By calling `AddTool`, you told the server: "I have a tool called `self.timer.start` that takes a number called `duration`."
2. **AI Intent**: When you speak, the LLM (Qwen 2.5) recognizes you want a timer. It sends a JSON command back to your device calling that specific tool.
3. **Local Logic**: Your ESP32 receives the JSON, runs the `StartTimer` function, and uses the `esp_timer` hardware to count down precisely while updating the LCD.

# ESP32-S3 Project Setup Guide

This guide will walk you through the complete process of setting up your development environment to customize your XiaoZhi ESP32-S3 device.

---

## 1. Installation: ESP-IDF Software

The **ESP-IDF** (Espressif IoT Development Framework) is the official development framework for ESP32 chips. You need it to build and flash code to your device.

### Step-by-Step Installation (Windows):
1. **Download the Installer**:
   - Go to the [ESP-IDF Windows Installer download page](https://docs.espressif.com/projects/esp-idf/en/latest/esp32s3/get-started/windows-setup.html).
   - Look for the **ESP-IDF Tools Installer**. We recommend downloading the **Offline Installer** (around 1GB) to ensure all components are included.
   - Select **ESP-IDF v5.5.2** (or the latest stable version).

2. **Run the Installer**:
   - Launch the `.exe` file.
   - **Check for Requirements**: The installer will check for Python and Git. If you don't have them, the installer can install them for you.
   - **Installation Path**: Use the default path (usually `C:\Espressif`). **Avoid paths with spaces** to prevent build errors.
   - **Select Components**: Keep all default components selected (drivers, tools, and the ESP32-S3 target).

3. **Complete the Setup**:
   - Once finished, you will see a shortcut on your desktop named **ESP-IDF PowerShell**. This is your primary command-line tool.

---

## 2. Extension Setup: VS Code

Using VS Code with the Espressif extension makes development much easier.

### Step 1: Install VS Code
- If you don't have it, download and install [Visual Studio Code](https://code.visualstudio.com/).

### Step 2: Install the Espressif IDF Extension
1. Open VS Code.
2. Click the **Extensions** icon on the left sidebar (or press `Ctrl+Shift+X`).
3. Search for **"Espressif IDF"**.
4. Click **Install**.

### Step 3: Configure the Extension
1. Once installed, press `F1` (or `Ctrl+Shift+P`) and type: `ESP-IDF: Configure ESP-IDF Extension`.
2. Select **"USE EXISTING SETUP"** (since you already installed the tools in Section 1).
3. The extension should automatically detect your ESP-IDF path (e.g., `C:\Espressif\frameworks\esp-idf-v5.5.2`).
4. Click **Save** or **Install** to finish the link.

---

## 3. Connection: Hardware & Computer

Now, let's connect your physical device to your computer.

### Step 1: Use a Data Cable
- **Important**: Use a high-quality **USB-C Data Cable**. Many USB-C cables (like those for simple charging) do not have data wires inside. If your computer doesn't "see" the device, try a different cable.

### Step 2: Plug It In
- Connect the USB-C cable to the **USB port** on your ESP32-S3 device.
- Plug the other end into your computer's USB port.

### Step 3: Verify the Connection (COM Port)
1. Right-click the Windows **Start** button and select **Device Manager**.
2. Expand the **Ports (COM & LPT)** section.
3. You should see a new entry, usually named something like:
   - `USB Serial Port (COM3)`
   - `Silicon Labs CP210x USB to UART Bridge (COMx)`
   - `USB JTAG/serial debug unit (COMx)`
4. **Remember the COM number** (e.g., COM3).

### Step 4: Select the Port in VS Code
1. Look at the bottom status bar in VS Code. You will see an icon that looks like a plug or a serial port.
2. Click on it and select your **COM port** from the list.
3. Click the icon that looks like a chip (Device Target) and select **esp32s3**.

---

## Final Verification
To ensure everything is working:
1. Open your project folder in VS Code.
2. Click the **Build** icon (the small fire/hammer icon) in the bottom status bar.
3. If it compiles successfully, click the **Flash** icon (the lightning bolt) to send the code to your device!

**Troubleshooting Tip**: If the flash fails, try holding the **BOOT button** on your device while clicking Flash.

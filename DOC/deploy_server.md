# Beginner's Guide to Deploying Xiaozhi AI Server

This guide will walk you through deploying your own AI server for the Xiaozhi ESP32 device. We will cover the costs, architecture suggestions, and provide a step-by-step setup using Docker.

## 1. Cost Analysis & Hosting Providers

Choosing where to host your server depends on whether you want to run AI models **locally** (on your hardware) or use **APIs** (like OpenAI/Gemini).

### **Category A: Free / Zero Cost (Highly Recommended for Beginners)**
*   **Your Home PC / Laptop:** If you have an existing computer, you can run the server for free.
    *   **Pros:** \$0 cost, use your existing GPU (if any) for local models.
    *   **Cons:** Your PC must stay on 24/7 if you want the device to work anytime.
*   **Google Cloud / Oracle Free Tier:** Some cloud providers offer small virtual machines for free.
    *   **Pros:** \$0 cost, stays on 24/7.
    *   **Cons:** Very low power; **cannot** run local AI models. You MUST use APIs (OpenAI/Gemini).

### **Category B: Low Cost (\$5 - \$15 / Month)**
*   **Providers:** DigitalOcean, Linode, Hetzner, or a Raspberry Pi 5.
*   **Strategy:** Use a small VPS (Virtual Private Server) and connect to **DeepSeek or OpenAI APIs**.
*   **Best For:** Most builders who want 100% reliability without keeping a PC on at home.

### **Category C: Professional / High Cost (\$40+ / Month)**
*   **Providers:** Lambda Labs, RunPod, AWS (GPU Instances).
*   **Strategy:** Rent a server with a powerful NVIDIA GPU to run models like DeepSeek-R1 or Llama-3 locally.
*   **Best For:** Advanced users who want total privacy and no API fees.

---

## 2. Our Architecture Suggestion
**For a beginner, we suggest the "Hybrid" approach:**
1.  **Server:** A small Cloud VPS (\$5/mo) or your Home PC.
2.  **Logic:** Use the Xiaozhi Python Server (Docker).
3.  **The "Brains":** Use **APIs** (DeepSeek is currently the cheapest and very powerful).

---

## 3. Step-by-Step Deployment (Docker)

Docker is the easiest way to deploy because it handles all the "insides" automatically.

### **Step 1: Install Docker**
- **Windows/Mac:** Download and install [Docker Desktop](https://www.docker.com/products/docker-desktop/).
- **Linux:** Run `curl -fsSL https://get.docker.com | sh`.

### **Step 2: Prepare Your Folder**
Create a new folder named `xiaozhi-server` and move into it:
```bash
mkdir xiaozhi-server
cd xiaozhi-server
```

### **Step 3: Create the Config File**
Create a file named `docker-compose.yml` and paste this in:
```yaml
version: '3'
services:
  xiaozhi-server:
    image: ghcr.io/xinnan-tech/xiaozhi-esp32-server:latest
    container_name: xiaozhi-server
    restart: always
    ports:
      - "8000:8000"
      - "8003:8003"
    volumes:
      - ./data:/opt/xiaozhi-esp32-server/data
```

### **Step 4: Launch!**
Run the following command in your terminal:
```bash
docker-compose up -d
```

### **Step 5: Connect Your ESP32**
1.  Find your server's IP address.
2.  Update your `main/boards/your-board/config.h` (or via the web config) to point to `ws://YOUR_IP:8000/xiaozhi/v1/`.

---

## 4. Understanding the Full Architecture (Layman's Terms)

You provided a detailed architecture diagram (see below). Here is what’s actually happening under the hood, explained simply.

### System Architecture Diagram
![Xiaozhi Full Architecture](images/architecture_full.png)

### What are all these boxes?

1.  **The "Live Connection" (WebSocket - Port 8000):**  
    Your ESP32 doesn't "call" the server like a website. It keeps a constant "tube" open. When you speak, audio flows through this tube. When the AI speaks, audio flows back. It’s like a phone call that never hangs up.

2.  **The Orchestrator (Python Server):**  
    Running in Docker, this is the "Brain" of the operation. It manages everything else. It receives your voice and decides which other expert needs to see it.

3.  **The "Experts" (ASR, LLM, TTS):**
    -   **ASR (Ear):** Hears the audio and writes it down as text.
    -   **LLM (Brain):** Reads the text and thinks of an answer. **Crucial:** The server usually doesn't "contain" the model. It sends a message (API Call) to a model hosted elsewhere (like OpenAI or a local Ollama server). This is why you don't need to download 50GB models to run the server.
    -   **TTS (Voice):** Reads the answer out loud into an audio file.

4.  **Manager (Port 8002):**  
    The website you use to manage your device, change voices, and set up your API keys.

5.  **Vision (Port 8003):**  
    Used if your device has a camera or if you send images to the AI.

6.  **MCP (Port 8004):**  
    "Model Context Protocol." This allows the AI to use "Tools." For example, the AI doesn't know the weather, but it can use a Tool to look it up for you.

### Does it use WebSockets?
**Yes.** All real-time audio and commands happen over WebSockets to ensure there is zero "waiting" time between you speaking and the AI hearing you.

### Does it download the model?
**No.** By default, the server is very lightweight because it uses **API Calls**. Even if you run a model on your own PC (using LM Studio or Ollama), the server still talks to it via an API. This makes the system modular—you can swap the "Brain" at any time without changing the server code.

---

## 5. Resource Estimates
*   **CPU:** 2 Cores (minimum).
*   **RAM:** 4GB (minimum for Docker + OS).
*   **GPU:** Not required if using Cloud APIs. 8GB+ VRAM required if running local LLMs on the same machine.

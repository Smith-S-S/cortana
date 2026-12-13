# Xiaozhi AI Server Architecture

This document explains how your ESP32 board communicates with the "Brain" in the cloud and how the server is designed to handle your voice commands.

## 1. High-Level Overview

The architecture is a **Client-Server** model designed for real-time voice interaction. Your ESP32 acts as the **Edge Device** (the ears and mouth), and the server acts as the **AI Gateway** (the brain).

```mermaid
graph TD
    A[ESP32 Board] -- WebSocket (Audio + JSON) --> B[Xiaozhi Server]
    B -- ASR --> C[Speech to Text]
    C -- Reasoning --> D[LLM / AI Model]
    D -- Logic Decision --> E{Is it a Tool Call?}
    E -- Yes --> F[MCP Tool Protocol]
    F -- JSON Command --> A
    E -- No --> G[TTS / Text to Speech]
    G -- Audio Flux --> A
```

---

## 2. Step-by-Step Communication Flow

### **Step 1: The Secure Handshake**
When your ESP32 starts, it connects to the server via **WebSocket (wss://)**. 
- It sends a "Hello" message listing its capabilities (e.g., "I have a screen," "I support MCP tool calls").
- It provides its unique `Device-Id` (MAC address) so the server knows exactly which board it's talking to.

### **Step 2: Voice Capture & Streaming**
When you hold the button and speak:
1.  **Local Processing:** The ESP32 captures audio from the microphone and compresses it using the **Opus codec** (to save bandwidth).
2.  **Streaming:** The audio is sent in real-time "chunks" to the server. The server doesn't wait for you to finish talking; it starts processing immediately (Streaming ASR).

### **Step 3: The "Brain" Processing**
Once the server gets the text (via ASR), it sends it to a **Large Language Model (LLM)** like GPT-4, DeepSeek, or a local model.
- **The AI's Choice:** The AI looks at the "Tools" your board registered (like our `self.timer.start`).
- **Triggering Action:** If you said "Set a timer," the AI identifies that the **Timer Tool** matches your intent perfectly.

### **Step 4: The Command Loop (MCP)**
This is the "magic" part:
1.  **Server side:** The AI generates a structured command: `{"tool": "self.timer.start", "duration": 10}`.
2.  **Transmission:** The server sends this JSON packet back down the WebSocket to your board.
3.  **Local Execution:** Your `mcp_server.cc` receives the JSON, finds the "Timer" code, and runs `StartTimer(10)`.

---

## 4. Deployment, Concurrency & LLM Integration

How does the server manage dozens of clients and where do the AI models actually live?

### **API vs. Local Models (How the LLM connects)**
The server is highly flexible. It can connect to an LLM in two ways:

1.  **Cloud APIs (Most Common):** The server connects to providers like **OpenAI (GPT-4), Google (Gemini), or DeepSeek** via HTTPS APIs. The models run on their supercomputers, and the Xiaozhi server simply sends the text and gets a response.
2.  **Local / Self-Hosted Models:** You can run models on your own hardware using tools like **Ollama, vLLM, or Xinference**. The Xiaozhi server connects to these local services over your home network. This is great for privacy and "offline" use.

### **Managing 10+ Clients (Concurrency)**
If 10 people ask a question at the same time, here is how the server handles it:

- **Asynchronous Architecture:** The server is built on **Python `asyncio`**. It doesn't "wait" for one person's AI to finish before talking to the next. It handles all network requests (audio streams, API calls) in parallel.
- **Connection Handlers:** Every client gets its own dedicated "sandbox" (a `ConnectionHandler` object). This ensures that User A's timer doesn't accidentally trigger on User B's board.
- **The "Model Resource" Secret:** You asked: *How can one model handle multiple people?*
    - **Continuous Batching:** Engines like **vLLM** or **Ollama** use a technique called "Continuous Batching." Instead of finishing User A's sentence before starting User B's, the GPU combines their prompts into one single mathematical operation. It calculates the "next word" for everyone simultaneously.
    - **Queuing:** If the model is extremely large or the hardware is weak, the server queues the requests. User B will see a slight delay while the server waits for the GPU to have a free "slot" to process their token.

### **Where is this actually deployed?**
Based on the code and official docs, here is the deployment "Blueprint":

1.  **The Infrastructure:** It is almost always deployed on a **Linux Server (Ubuntu)**.
2.  **The Platform:** Most users use **Cloud VPS** providers like **AWS, Alibaba Cloud, or DigitalOcean**. Because it needs a GPU for local models, people often use "GPU Cloud" providers.
3.  **The Method (Docker):** The server is "containerized." This means instead of installing Python and 100 libraries manually, you just run `docker compose up`. This bundles the code, the environment, and the dependencies into one package that runs the same on any computer.
4.  **Local Deployment:** Because it's Python/Docker, many people simply run it on their **Home PC (Windows + WSL2)** or a **Mac (M1/M2/M3)** using the CPU if they don't have a high-end GPU.

### **Deployment Architecture Diagram**

```mermaid
graph LR
    subgraph "Your Home / Office"
        E1[ESP32 #1]
        E2[ESP32 #2]
        E3[ESP32 #10]
    end

    subgraph "Deployment Server (VPS or Local PC)"
        S[Xiaozhi Server]
        W[WebSocket Manager]
        C[Concurrency Handler]
    end

    subgraph "AI Brains"
        A1[Cloud APIs: OpenAI/Gemini]
        A2[Local Models: Ollama/vLLM]
    end

    E1 & E2 & E3 <--> W
    W <--> C
    C <--> A1
    C <--> A2
```

---

## 5. Where is the Server Code?

The current project is the **ESP32 Firmware (Client)**. The server-side code is maintained in separate repositories. Depending on your preferred language, you can use these:

- **Python Server (Official/Main):** [xinnan-tech/xiaozhi-esp32-server](https://github.com/xinnan-tech/xiaozhi-esp32-server)
- **Java Server:** [joey-zhou/xiaozhi-esp32-server-java](https://github.com/joey-zhou/xiaozhi-esp32-server-java)
- **Golang Server:** [AnimeAIChat/xiaozhi-server-go](https://github.com/AnimeAIChat/xiaozhi-server-go)

**Summary for Python Developers**

If you want to see the server-side code, it is usually located in a separate repository (the **Xiaozhi-Server**). It uses:
- **WebSockets** for the persistent connection.
- **Asynchronous Python (`asyncio`)** to handle multiple boards at once.
- **Docker** to make it "one-click" to deploy all the complex AI models.

**In layman's terms:** The ESP32 is just a remote control with a speaker and microphone. The server is the computer that does all the "thinking" and tells the remote control what to do!

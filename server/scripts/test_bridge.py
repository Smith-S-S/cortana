#!/usr/bin/env python3
"""Simulate ESP32 client to test xiaozhi-bridge pipeline."""
import websocket
import json
import time
import os
import sys

ws = websocket.create_connection(
    "ws://localhost:8001/xiaozhi/v1/",
    header=["Device-Id: test-sim-001", "Protocol-Version: 1"],
)

# Hello handshake
ws.send(json.dumps({
    "type": "hello", "version": 1, "transport": "websocket",
    "audio_params": {"format": "opus", "sample_rate": 16000, "channels": 1, "frame_duration": 60}
}))
resp = ws.recv()
print("Hello resp:", resp[:120])

# Start listening
ws.send(json.dumps({"type": "listen", "state": "start", "mode": "auto"}))

# Send 30 fake audio frames (~1.8s of "audio")
for i in range(30):
    ws.send(os.urandom(140), opcode=2)
    time.sleep(0.06)

print("Sent 30 frames, waiting for silence detection + pipeline...")
time.sleep(2)

# Collect all responses
ws.settimeout(30)
responses = []
try:
    while True:
        msg = ws.recv()
        if isinstance(msg, bytes):
            responses.append(f"binary:{len(msg)}b")
            if len(responses) % 20 == 0:
                print(f"  ...received {len(responses)} frames")
        else:
            responses.append(msg)
            print("JSON:", msg[:300])
except Exception as e:
    print(f"Recv ended: {e}")

binary_count = sum(1 for r in responses if r.startswith("binary:"))
json_count = len(responses) - binary_count
print(f"\nTotal: {json_count} JSON messages, {binary_count} binary frames")
ws.close()
print("Test complete")

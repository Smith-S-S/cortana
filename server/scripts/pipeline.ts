/**
 * Voice pipeline: ASR -> Agent -> TTS
 *
 * 1. Collect opus audio chunks from ESP32
 * 2. Transcribe via Google Gemini (base64 audio)
 * 3. Send transcription to OpenClaw embedded agent
 * 4. Convert agent response text to speech
 * 5. Stream TTS audio back to ESP32
 */

import crypto from "node:crypto";
import fs from "node:fs/promises";
import path from "node:path";
import type { DeviceSession } from "./session.js";
import { serializeMessage, wrapAudioPayload } from "./protocol.js";
import { loadCoreAgentDeps, type CoreConfig } from "./core-bridge.js";

type Logger = {
  info: (msg: string) => void;
  warn: (msg: string) => void;
  error: (msg: string) => void;
};

type TtsRuntime = {
  textToSpeechTelephony: (params: {
    text: string;
    cfg: CoreConfig;
    prefsPath?: string;
  }) => Promise<{
    success: boolean;
    audioBuffer?: Buffer;
    sampleRate?: number;
    provider?: string;
    error?: string;
  }>;
};

export type PipelineOptions = {
  coreConfig: CoreConfig;
  ttsRuntime: TtsRuntime;
  logger: Logger;
};

/**
 * Resolve Google API key from OpenClaw auth profiles.
 */
async function resolveGoogleApiKey(logger: Logger): Promise<string | null> {
  // Check env var first
  const envKey = process.env.GOOGLE_API_KEY?.trim();
  if (envKey) return envKey;

  // Read from OpenClaw auth profiles
  try {
    const homedir = process.env.HOME || process.env.USERPROFILE || "";
    const profilesPath = path.join(homedir, ".openclaw", "agents", "main", "agent", "auth-profiles.json");
    const raw = await fs.readFile(profilesPath, "utf8");
    const data = JSON.parse(raw);
    const profiles = data.profiles || {};

    // Look for google API key profile
    for (const [id, profile] of Object.entries(profiles) as [string, any][]) {
      if (id.startsWith("google:") && profile.type === "api_key" && profile.key) {
        return profile.key;
      }
    }
  } catch (err) {
    logger.warn(`[pipeline] Could not read auth profiles: ${err}`);
  }

  return null;
}

/**
 * Transcribe audio using Google Gemini API.
 * Sends raw opus audio as base64 inline data.
 */
async function transcribeAudio(
  audioBuffer: Buffer,
  logger: Logger,
): Promise<string | null> {
  const apiKey = await resolveGoogleApiKey(logger);
  if (!apiKey) {
    logger.error("[pipeline] No Google API key found for ASR");
    return null;
  }

  try {
    const base64Audio = audioBuffer.toString("base64");

    const requestBody = {
      contents: [
        {
          parts: [
            {
              inline_data: {
                mime_type: "audio/ogg",
                data: base64Audio,
              },
            },
            {
              text: "Transcribe this audio exactly as spoken. Output ONLY the transcription text, nothing else. If the audio is in Chinese, transcribe in Chinese characters.",
            },
          ],
        },
      ],
      generationConfig: {
        temperature: 0,
        maxOutputTokens: 1024,
      },
    };

    const url = `https://generativelanguage.googleapis.com/v1beta/models/gemini-2.5-flash:generateContent?key=${apiKey}`;

    const response = await fetch(url, {
      method: "POST",
      headers: { "Content-Type": "application/json" },
      body: JSON.stringify(requestBody),
    });

    if (!response.ok) {
      const text = await response.text();
      logger.error(`[pipeline] Gemini API error: ${response.status} ${text.slice(0, 500)}`);
      return null;
    }

    const result = await response.json() as any;
    const text = result.candidates?.[0]?.content?.parts?.[0]?.text?.trim();

    if (!text) {
      logger.warn("[pipeline] Gemini returned empty transcription");
      return null;
    }

    return text;
  } catch (err) {
    logger.error(`[pipeline] Gemini transcription failed: ${err}`);
    return null;
  }
}

/**
 * Run the OpenClaw embedded agent with the transcribed text.
 */
async function runAgent(
  session: DeviceSession,
  text: string,
  opts: PipelineOptions,
): Promise<string | null> {
  const { coreConfig, logger } = opts;

  let deps: Awaited<ReturnType<typeof loadCoreAgentDeps>>;
  try {
    deps = await loadCoreAgentDeps();
  } catch (err) {
    logger.error(`[pipeline] Failed to load core agent deps: ${err}`);
    return null;
  }

  const agentId = "main";
  const storePath = deps.resolveStorePath(coreConfig.session?.store, { agentId });
  const agentDir = deps.resolveAgentDir(coreConfig, agentId);
  const workspaceDir = deps.resolveAgentWorkspaceDir(coreConfig, agentId);
  await deps.ensureAgentWorkspace({ dir: workspaceDir });

  const sessionStore = deps.loadSessionStore(storePath);
  const sessionKey = session.agentSessionKey;
  let entry = sessionStore[sessionKey] as
    | { sessionId: string; updatedAt: number }
    | undefined;

  if (!entry) {
    entry = { sessionId: crypto.randomUUID(), updatedAt: Date.now() };
    sessionStore[sessionKey] = entry;
    await deps.saveSessionStore(storePath, sessionStore);
  }

  const sessionFile = deps.resolveSessionFilePath(entry.sessionId, entry, {
    agentId,
  });

  // Use openrouter/auto which has a configured API key
  const provider = "openrouter";
  const model = "auto";
  logger.info(`[pipeline] Using model: ${provider}/${model}`);
  const thinkLevel = deps.resolveThinkingDefault({
    cfg: coreConfig,
    provider,
    model,
  });

  const identity = deps.resolveAgentIdentity(coreConfig, agentId);
  const agentName = identity?.name?.trim() || "assistant";

  const extraSystemPrompt =
    `You are ${agentName}, a voice assistant on an ESP32 device. ` +
    `Keep responses brief (1-3 sentences). Be conversational and natural. ` +
    `The user is speaking to you via a microphone. ` +
    `Device ID: ${session.deviceId}.`;

  const timeoutMs = deps.resolveAgentTimeoutMs({ cfg: coreConfig });
  const runId = `xiaozhi:${session.deviceId}:${Date.now()}`;

  try {
    const result = await deps.runEmbeddedPiAgent({
      sessionId: entry.sessionId,
      sessionKey,
      messageProvider: "xiaozhi",
      sessionFile,
      workspaceDir,
      config: coreConfig,
      prompt: text,
      provider,
      model,
      thinkLevel,
      verboseLevel: "off",
      timeoutMs,
      runId,
      lane: "xiaozhi",
      extraSystemPrompt,
      agentDir,
    });

    const texts = (result.payloads ?? [])
      .filter((p) => p.text && !p.isError)
      .map((p) => p.text?.trim())
      .filter(Boolean);

    return texts.join(" ") || null;
  } catch (err) {
    logger.error(`[pipeline] Agent call failed: ${err}`);
    return null;
  }
}

/**
 * Convert text to speech using Edge TTS and stream audio frames back to ESP32.
 * Edge TTS outputs MP3 chunks which we send as binary frames.
 */
async function synthesizeAndStream(
  session: DeviceSession,
  text: string,
  opts: PipelineOptions,
): Promise<void> {
  const { logger } = opts;

  // Signal TTS start
  session.ws.send(serializeMessage({ type: "tts", state: "start", text }));
  session.ws.send(
    serializeMessage({ type: "tts", state: "sentence_start", text }),
  );
  session.isSpeaking = true;

  try {
    // Use Edge TTS directly — it's already installed as an OpenClaw dependency
    const { EdgeTTS } = await import("node-edge-tts");
    const tts = new EdgeTTS({ voice: "zh-CN-XiaoxiaoNeural" });

    // Generate audio to a temp file
    const tmpDir = process.env.TMPDIR || process.env.HOME || "/tmp";
    const tmpFile = path.join(tmpDir, `xiaozhi-tts-${Date.now()}.mp3`);
    await tts.ttsPromise(text, tmpFile);

    const audioBuffer = await fs.readFile(tmpFile);
    // Clean up temp file
    fs.unlink(tmpFile).catch(() => {});
    logger.info(`[pipeline] TTS generated ${audioBuffer.length} bytes of audio`);

    if (session.aborted || audioBuffer.length === 0) {
      session.ws.send(serializeMessage({ type: "tts", state: "stop" }));
      session.isSpeaking = false;
      return;
    }

    // Stream audio as binary frames (ESP32 will decode)
    // Send in ~4KB chunks to avoid overwhelming the WebSocket
    const frameSize = 4096;
    let framesSent = 0;

    for (let offset = 0; offset < audioBuffer.length; offset += frameSize) {
      if (session.aborted) {
        logger.info("[pipeline] TTS streaming aborted");
        break;
      }

      const chunk = audioBuffer.subarray(
        offset,
        Math.min(offset + frameSize, audioBuffer.length),
      );
      const wrapped = wrapAudioPayload(chunk);
      session.ws.send(wrapped);
      framesSent++;

      // Rate-limit to avoid flooding
      await new Promise((resolve) => setTimeout(resolve, 20));
    }

    logger.info(`[pipeline] Streamed ${framesSent} TTS frames to ${session.deviceId}`);
    session.ws.send(serializeMessage({ type: "tts", state: "stop" }));
  } catch (err) {
    logger.error(`[pipeline] TTS failed: ${err}`);
    session.ws.send(serializeMessage({ type: "tts", state: "stop" }));
  } finally {
    session.isSpeaking = false;
  }
}

/**
 * Main pipeline: process accumulated audio from a listen session.
 */
export async function processVoicePipeline(
  session: DeviceSession,
  opts: PipelineOptions,
): Promise<void> {
  const { logger } = opts;

  if (session.audioChunks.length === 0) {
    logger.warn(`[pipeline] No audio chunks for device ${session.deviceId}`);
    return;
  }

  // 1. Combine audio chunks
  const audioBuffer = Buffer.concat(session.audioChunks);
  logger.info(
    `[pipeline] Processing ${session.audioChunks.length} chunks (${audioBuffer.length} bytes) from ${session.deviceId}`,
  );

  // 2. Transcribe (ASR via Gemini)
  const transcription = await transcribeAudio(audioBuffer, logger);
  if (!transcription) {
    logger.warn("[pipeline] Empty transcription — skipping");
    return;
  }

  logger.info(`[pipeline] STT: "${transcription}"`);

  // Send STT result to device
  session.ws.send(serializeMessage({ type: "stt", text: transcription }));

  if (session.aborted) {
    logger.info("[pipeline] Aborted after STT");
    return;
  }

  // 3. Run agent
  const response = await runAgent(session, transcription, opts);
  if (!response) {
    logger.warn("[pipeline] No agent response");
    return;
  }

  logger.info(`[pipeline] Agent: "${response.slice(0, 100)}..."`);

  if (session.aborted) {
    logger.info("[pipeline] Aborted after agent");
    return;
  }

  // 4. TTS and stream back
  await synthesizeAndStream(session, response, opts);
}

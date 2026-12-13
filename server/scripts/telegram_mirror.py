import os
import re
import asyncio
import logging
import requests
from telegram import Update
from telegram.ext import ApplicationBuilder, ContextTypes, MessageHandler, filters

# Configuration
TELEGRAM_BOT_TOKEN = os.environ.get("TELEGRAM_BOT_TOKEN", "your-bot-token-here")
ESP32_DEVICE_ID = os.environ.get("ESP32_DEVICE_ID", "your-device-id-here")
XIAOZHI_SERVER_URL = os.environ.get("XIAOZHI_SERVER_URL", "http://localhost:8003/xiaozhi/speak")

# Logging setup
logging.basicConfig(
    format='%(asctime)s - %(name)s - %(levelname)s - %(message)s',
    level=logging.INFO
)
logger = logging.getLogger(__name__)

def clean_text(text: str) -> str:
    """
    Remove code blocks, markdown, and commands from the text for TTS.
    """
    if not text:
        return ""
        
    # Remove bot commands (starting with /)
    if text.startswith('/'):
        return ""
        
    # Remove code blocks (```code```)
    text = re.sub(r'```.*?```', '', text, flags=re.DOTALL)
    
    # Remove inline code (`code`)
    text = re.sub(r'`.*?`', '', text)
    
    # Simple markdown removal (links, bold, italic)
    text = re.sub(r'\[(.*?)\]\(.*?\)', r'\1', text) # Links
    text = re.sub(r'[*_]{1,2}(.*?)[*_]{1,2}', r'\1', text) # Bold/Italic
    
    # Strip whitespace
    text = re.sub(r'\s+', ' ', text).strip()
    
    return text

async def forward_to_esp32(text: str):
    """
    Forward the cleaned text to xiaozhi-server HTTP API.
    """
    if not text:
        return
        
    payload = {
        "device_id": ESP32_DEVICE_ID,
        "text": text
    }
    
    try:
        logger.info(f"Forwarding to ESP32 ({ESP32_DEVICE_ID}): {text}")
        # Run synchronous requests.post in a thread to not block the event loop
        loop = asyncio.get_running_loop()
        response = await loop.run_in_executor(
            None, 
            lambda: requests.post(XIAOZHI_SERVER_URL, json=payload, timeout=5)
        )
        
        if response.status_code == 200:
            logger.info("Successfully forwarded to server")
        else:
            logger.error(f"Server returned error: {response.status_code} - {response.text}")
            
    except Exception as e:
        logger.error(f"Failed to forward to server: {e}")

async def handle_message(update: Update, context: ContextTypes.DEFAULT_TYPE):
    """
    Handle incoming Telegram messages.
    """
    if not update.message or not update.message.text:
        return
        
    raw_text = update.message.text
    logger.info(f"Received message from Telegram: {raw_text[:50]}...")
    
    cleaned_text = clean_text(raw_text)
    
    if cleaned_text:
        await forward_to_esp32(cleaned_text)
    else:
        logger.info("Message was filtered out (empty or non-conversational)")

if __name__ == '__main__':
    if TELEGRAM_BOT_TOKEN == "your-bot-token-here":
        print("ERROR: Please set TELEGRAM_BOT_TOKEN environment variable.")
        exit(1)
        
    logger.info("Starting Telegram Mirroring Bot...")
    application = ApplicationBuilder().token(TELEGRAM_BOT_TOKEN).build()
    
    # Register message handler for text messages that are not commands
    message_handler = MessageHandler(filters.TEXT & (~filters.COMMAND), handle_message)
    application.add_handler(message_handler)
    
    application.run_polling()

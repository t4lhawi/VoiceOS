/// VoiceOS — Phase 1
///
/// ESP32 firmware: button-press-driven voice capture streamed over
/// WebSockets to a FastAPI / faster-whisper backend.
///
/// Flow:
///   1. Press  → start streaming I2S frames as binary WS messages.
///   2. Release → send a {"type":"stop"} control frame; backend
///                transcribes and replies with {"type":"transcript"}.
///   3. Transcript is printed on the Serial Monitor.
#include <Arduino.h>
#include <ArduinoJson.h>
#include "soc/soc.h"
#include "soc/rtc_cntl_reg.h"
#include "config.h"
#include "logger.h"
#include "wifi_manager.h"
#include "ws_client.h"
#include "audio_capture.h"
#include "button_handler.h"

// ---------------------------------------------------------------------
// Global state
// ---------------------------------------------------------------------
WifiManager   wifi;
WsClient      ws;
AudioCapture  mic;
ButtonHandler button;

bool   is_recording = false;
size_t session_bytes_sent = 0;
unsigned long recording_started_ms = 0;

int16_t pcm_buffer[config::I2S_READ_LEN];

// ---------------------------------------------------------------------
// Helpers
// ---------------------------------------------------------------------
void ensureWifi() {
    if (wifi.isConnected()) return;
    while (!wifi.connect()) {
        delay(config::WIFI_RETRY_DELAY_MS);
    }
}

void handleServerMessage(const String& type, const String& text) {
    if (type == "ready") {
        logger::logInfo(config::LOG_TAG, "Backend says: ready");
    } else if (type == "transcript") {
        Serial.println();
        Serial.println("----------------------------------------");
        Serial.print(">>> Transcript: ");
        Serial.println(text);
        Serial.println("----------------------------------------");
        Serial.println("Press the button to record again.");
    } else if (type == "error") {
        logger::logError(config::LOG_TAG, "Server error: %s", text.c_str());
    } else if (type == "info") {
        logger::logInfo(config::LOG_TAG, "Server info: %s", text.c_str());
    } else {
        logger::logWarn(config::LOG_TAG, "Unknown server type '%s': %s",
                        type.c_str(), text.c_str());
    }
}

void startRecording() {
    if (is_recording) return;
    if (!ws.isConnected()) {
        logger::logWarn(config::LOG_TAG, "Not connected — cannot record");
        return;
    }
    is_recording = true;
    session_bytes_sent = 0;
    recording_started_ms = millis();
    Serial.println();
    Serial.println(">> Recording… release the button to stop.");
}

void stopRecording() {
    if (!is_recording) return;
    is_recording = false;
    logger::logInfo(config::LOG_TAG,
                    "Recording stopped (%.2fs, %u bytes sent)",
                    (millis() - recording_started_ms) / 1000.0f,
                    (unsigned)session_bytes_sent);
    ws.sendStop();
}

void pumpAudio() {
    if (!is_recording) return;

    if (millis() - recording_started_ms > config::MAX_RECORDING_MS) {
        logger::logWarn(config::LOG_TAG, "Hit MAX_RECORDING_MS — auto-stopping");
        stopRecording();
        return;
    }

    const size_t bytes_read = mic.read(pcm_buffer, config::I2S_READ_LEN, 50);
    if (bytes_read == 0) return;

    const uint8_t* pcm_bytes = reinterpret_cast<const uint8_t*>(pcm_buffer);
    if (!ws.sendBinary(pcm_bytes, bytes_read)) {
        logger::logWarn(config::LOG_TAG, "WebSocket send failed — pausing");
    } else {
        session_bytes_sent += bytes_read;
    }
}

// ---------------------------------------------------------------------
// Arduino entry points
// ---------------------------------------------------------------------
void setup() {
    // Run at 80 MHz instead of the default 240 MHz. The firmware is
    // I/O-bound (I2S reads + WebSocket sends), not compute-bound, and
    // the lower clock roughly halves the chip's current draw — which
    // matters on a USB-powered dev board where brownouts are common.
    setCpuFrequencyMhz(80);
    
    WRITE_PERI_REG(RTC_CNTL_BROWN_OUT_REG, 0);

    Serial.begin(115200);
    delay(200);
    Serial.println();
    Serial.println("========================================");
    Serial.println("  VoiceOS Phase 1 — ESP32 firmware");
    Serial.println("========================================");

    button.begin();
    if (!mic.begin()) {
        logger::logError(config::LOG_TAG, "Microphone init failed — halting");
        while (true) delay(1000);
    }

    ensureWifi();
    ws.onMessage(handleServerMessage);
    ws.begin();
    logger::logInfo(config::LOG_TAG,
                    "Ready — press the button to record.");
}

void loop() {
    if (!wifi.isConnected()) ensureWifi();
    ws.loop();
    button.loop();

    if (button.wasPressed())  startRecording();
    if (button.wasReleased()) stopRecording();

    pumpAudio();
}
#pragma once
namespace config {

// ---- Wi-Fi ----
constexpr const char* WIFI_SSID     = "M-LINK";
constexpr const char* WIFI_PASSWORD = "22092005";
constexpr unsigned long WIFI_CONNECT_TIMEOUT_MS = 15000;
constexpr unsigned long WIFI_RETRY_DELAY_MS     = 3000;

// ---- Backend ----
constexpr const char* WS_HOST        = "192.168.1.100";
constexpr uint16_t    WS_PORT        = 8000;
constexpr const char* WS_PATH        = "/ws/stt";
constexpr unsigned long WS_RETRY_DELAY_MS = 2000;

// ---- I2S microphone (INMP441) ----
constexpr int I2S_MIC_BCLK = 17;  // Serial Clock (SCK)
constexpr int I2S_MIC_LRC  = 18;  // Word Select (WS / LRCLK)
constexpr int I2S_MIC_DIN  = 16;  // Data In (SD)

// ---- Push button ----
constexpr int BUTTON_PIN        = 27;          // GPIO for the push button
constexpr bool BUTTON_ACTIVE_LOW = true;       // true: pressed = LOW (use pull-up)
constexpr unsigned long BUTTON_DEBOUNCE_MS = 35;

// ---- Audio ----
constexpr uint32_t SAMPLE_RATE_HZ = 16000;
constexpr int      I2S_CHANNELS   = 1;          // mono
constexpr int      I2S_SAMPLE_BITS = 16;
constexpr int      I2S_READ_LEN    = 1024;      // samples per read (= bytes for int16 mono)
constexpr unsigned long MAX_RECORDING_MS = 30000; // safety cap

// ---- Logging ----
constexpr const char* LOG_TAG = "VoiceOS";

}
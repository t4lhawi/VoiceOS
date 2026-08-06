#pragma once
#include <Arduino.h>
#include <ArduinoJson.h>
#include <WebSocketsClient.h>
#include <functional>
#include "config.h"
#include "logger.h"

class WsClient {
  public:
    using MessageCallback = std::function<void(const String& type, const String& text)>;

    WsClient() : client_() {}

    void onMessage(MessageCallback cb) { on_message_ = std::move(cb); }

    void begin() {
        client_.onEvent([this](WStype_t type, uint8_t* payload, size_t length) {
            this->handleEvent(type, payload, length);
        });

        String url = String("ws://") + config::WS_HOST + ":" + config::WS_PORT + config::WS_PATH;
        logger::logInfo(config::LOG_TAG, "Connecting to %s", url.c_str());
        client_.begin(config::WS_HOST, config::WS_PORT, String(config::WS_PATH));
        client_.setReconnectInterval(config::WS_RETRY_DELAY_MS);
        client_.enableHeartbeat(15000, 3000, 2);
    }

    void loop() { client_.loop(); }

    bool isConnected() { return client_.isConnected(); }

    bool sendBinary(const uint8_t* data, size_t length) {
        if (!isConnected() || length == 0) return false;
        return client_.sendBIN(data, length);
    }

    bool sendStop() {
        if (!isConnected()) return false;
        return client_.sendTXT("{\"type\":\"stop\"}");
    }

  private:
    void handleEvent(WStype_t type, uint8_t* payload, size_t length) {
        switch (type) {
            case WStype_CONNECTED:
                logger::logInfo(config::LOG_TAG, "WebSocket connected");
                break;
            case WStype_DISCONNECTED:
                logger::logWarn(config::LOG_TAG, "WebSocket disconnected");
                break;
            case WStype_TEXT: {
                if (!on_message_ || !payload) return;
                JsonDocument doc;
                const DeserializationError err = deserializeJson(doc, payload, length);
                if (err) {
                    logger::logWarn(config::LOG_TAG, "Bad JSON from server: %s",
                                    err.c_str());
                    return;
                }
                const char* t = doc["type"] | "info";
                const char* txt = doc["text"] | "";
                on_message_(String(t), String(txt));
                break;
            }
            case WStype_BIN:
            case WStype_PING:
            case WStype_PONG:
                // Ignored in Phase 1.
                break;
            case WStype_ERROR:
                logger::logWarn(config::LOG_TAG, "WebSocket error event");
                break;
            default:
                break;
        }
    }

    WebSocketsClient client_;
    MessageCallback on_message_;
};
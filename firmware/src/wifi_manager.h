#pragma once
#include <Arduino.h>
#include <WiFi.h>
#include "config.h"
#include "logger.h"

class WifiManager {
  public:
    bool connect() {
        WiFi.mode(WIFI_STA);
        WiFi.begin(config::WIFI_SSID, config::WIFI_PASSWORD);

        logger::logInfo(config::LOG_TAG, "Connecting to Wi-Fi '%s'…", config::WIFI_SSID);

        const unsigned long start = millis();
        while (WiFi.status() != WL_CONNECTED) {
            if (millis() - start > config::WIFI_CONNECT_TIMEOUT_MS) {
                logger::logWarn(config::LOG_TAG, "Wi-Fi timeout — retrying");
                return false;
            }
            delay(250);
        }

        WiFi.setTxPower(WIFI_POWER_17dBm);

        logger::logInfo(config::LOG_TAG, "Wi-Fi connected, IP=%s, RSSI=%d dBm",
                        WiFi.localIP().toString().c_str(), WiFi.RSSI());
        return true;
    }

    bool isConnected() const { return WiFi.status() == WL_CONNECTED; }
};
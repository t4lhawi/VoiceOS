#pragma once

#include <Arduino.h>

namespace logger {

inline void begin(unsigned long baud) { Serial.begin(baud); }

template <typename... Args>
inline void logInfo(const char* tag, const char* fmt, Args... args) {
    Serial.printf("[INFO ] %s: ", tag);
    Serial.printf(fmt, args...);
    Serial.println();
}

template <typename... Args>
inline void logWarn(const char* tag, const char* fmt, Args... args) {
    Serial.printf("[WARN ] %s: ", tag);
    Serial.printf(fmt, args...);
    Serial.println();
}

template <typename... Args>
inline void logError(const char* tag, const char* fmt, Args... args) {
    Serial.printf("[ERROR] %s: ", tag);
    Serial.printf(fmt, args...);
    Serial.println();
}

}
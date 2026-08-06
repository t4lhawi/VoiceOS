#pragma once
#include <Arduino.h>
#include "config.h"
#include "logger.h"

class ButtonHandler {
  public:
    explicit ButtonHandler(int pin = config::BUTTON_PIN,
                           bool active_low = config::BUTTON_ACTIVE_LOW)
        : pin_(pin), active_low_(active_low) {}

    void begin() {
        pinMode(pin_, active_low_ ? INPUT_PULLUP : INPUT);
        last_raw_state_     = digitalRead(pin_);
        stable_pressed_     = pressed_from_raw(last_raw_state_);
        transition_pending_ = false;
    }

    void loop() {
        const bool raw = digitalRead(pin_);
        const unsigned long now = millis();

        if (raw != last_raw_state_) {
            last_raw_state_ = raw;
            last_change_ms_ = now;
            return; 
        }
        if ((now - last_change_ms_) < config::BUTTON_DEBOUNCE_MS) return;

        const bool pressed_now = pressed_from_raw(raw);
        if (pressed_now != stable_pressed_) {
            stable_pressed_     = pressed_now;
            transition_pending_ = true;
        }
    }

    bool wasPressed() { return consume_edge(true); }

    bool wasReleased() { return consume_edge(false); }

    bool isPressed() const { return stable_pressed_; }

  private:
    bool pressed_from_raw(bool level_high) const {
        return active_low_ ? !level_high : level_high;
    }

    bool consume_edge(bool want_pressed) {
        if (!transition_pending_) return false;
        if (stable_pressed_ != want_pressed) return false;
        transition_pending_ = false;
        return true;
    }

    int pin_;
    bool active_low_;
    bool last_raw_state_     = false;
    bool stable_pressed_     = false;
    bool transition_pending_ = false;
    unsigned long last_change_ms_ = 0;
};
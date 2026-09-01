// ============================================================
// BuzzerManager.cpp — Active Buzzer Alerts
// ESP32-S2 Road Speed Monitoring System
// ZIT StudyHub | Manda Thomas
// ============================================================

#include "BuzzerManager.h"

BuzzerManager::BuzzerManager()
    : _lastBeepMs(0), _buzzerOn(false), _buzzerOffAt(0) {}

void BuzzerManager::begin() {
    pinMode(BUZZER_PIN, OUTPUT);
    digitalWrite(BUZZER_PIN, LOW);
    beep(100);   // boot confirmation
    Serial.printf("[Buzzer] Ready on pin %d\n", BUZZER_PIN);
}

void BuzzerManager::update(const SystemState& state) {
    _tick();
    if (_buzzerOn) return;

    unsigned long now = millis();

    if (state.speedingActive) {
        if (now - _lastBeepMs >= BUZZER_SPEED_INTERVAL_MS) {
            _startBeep(BUZZER_SPEED_DURATION_MS);
            _lastBeepMs = now;
        }
    } else if (state.hazardActive) {
        if (now - _lastBeepMs >= BUZZER_HAZARD_INTERVAL_MS) {
            _startBeep(BUZZER_HAZARD_DURATION_MS);
            _lastBeepMs = now;
        }
    }
}

void BuzzerManager::beep(uint16_t durationMs) {
    _startBeep(durationMs);
}

void BuzzerManager::_startBeep(uint16_t durationMs) {
    digitalWrite(BUZZER_PIN, HIGH);
    _buzzerOn    = true;
    _buzzerOffAt = millis() + durationMs;
}

void BuzzerManager::_tick() {
    if (_buzzerOn && millis() >= _buzzerOffAt) {
        digitalWrite(BUZZER_PIN, LOW);
        _buzzerOn = false;
    }
}

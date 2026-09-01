// ============================================================
// BuzzerManager.h — Active Buzzer Alert Manager
// ESP32-S2 Road Speed Monitoring System
// ZIT StudyHub | Manda Thomas
// ============================================================

#pragma once
#include <Arduino.h>
#include "Config.h"
#include "DataModels.h"

class BuzzerManager {
public:
    BuzzerManager();
    void begin();
    void update(const SystemState& state);
    void beep(uint16_t durationMs);

private:
    unsigned long _lastBeepMs;
    bool          _buzzerOn;
    unsigned long _buzzerOffAt;
    void _startBeep(uint16_t durationMs);
    void _tick();
};

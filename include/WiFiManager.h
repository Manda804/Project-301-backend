// ============================================================
// WiFiManager.h — WiFi Connection Manager
// ESP32-S2 Road Speed Monitoring System
// ZIT StudyHub | Manda Thomas
// ============================================================

#pragma once
#include <Arduino.h>
#include <WiFi.h>
#include "Config.h"

class WiFiManager {
public:
    WiFiManager();
    bool   connectWiFi();
    bool   checkWiFi();
    bool   isConnected() const;
    String localIP()     const;

private:
    uint8_t       _retryCount;
    unsigned long _lastAttemptMs;
};

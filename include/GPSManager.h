// ============================================================
// GPSManager.h — GPS Module Interface (NEO-6M/7M/8M)
// ESP32 Road Speed Monitoring System
// ZIT StudyHub | Manda Thomas
//
// Provides position (lat/lon), altitude, and satellite count.
// Speed comes from OBD — not read here.
//
// Three display states:
//   NO MODULE — no NMEA bytes seen on UART after boot
//   SEARCHING — module detected, waiting for satellite fix
//   FIX       — valid position available
// ============================================================

#pragma once
#include <Arduino.h>
#include <TinyGPSPlus.h>
#include "Config.h"
#include "DataModels.h"

class GPSManager {
public:
    GPSManager();
    void begin();
    void update();
    void read(GPSData& outData);
    bool hasFix()            const;
    bool isModuleDetected()  const { return _moduleDetected; }

private:
    TinyGPSPlus _parser;
    bool        _moduleDetected;
};

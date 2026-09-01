// ============================================================
// StorageManager.h — SD Card & JSON Database Interface
// ESP32 Road Speed Monitoring System
// ZIT StudyHub | Manda Thomas
// ============================================================

#pragma once
#include <Arduino.h>
#include <SD.h>
#include <SPI.h>
#include <ArduinoJson.h>
#include "Config.h"
#include "DataModels.h"

#define MAX_ROADS   80
#define MAX_HAZARDS 96

class StorageManager {
public:
    StorageManager();
    bool initSD();
    bool loadRoadDatabase();
    bool loadHazardDatabase();
    bool loadMapVersion(MapVersion& outVersion);
    const Road*   getRoads(uint16_t& outCount)   const;
    const Hazard* getHazards(uint16_t& outCount) const;
    bool writeFile(const char* path, const String& content);
    bool writeMapVersion(const char* newVersion);
    bool isReady() const { return _ready; }

private:
    // Dedicated VSPI instance for SD card — keeps it off the
    // shared SPI bus that the TFT uses (HSPI)
    SPIClass _sdSPI;

    bool     _ready;
    Road     _roads[MAX_ROADS];
    uint16_t _roadCount;
    Hazard   _hazards[MAX_HAZARDS];
    uint16_t _hazardCount;

    String _readFile(const char* path);
    bool   _verifyCard();
};

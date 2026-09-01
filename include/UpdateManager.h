// ============================================================
// UpdateManager.h — Map Version Check & OTA Download
// ESP32-S2 Road Speed Monitoring System
// ZIT StudyHub | Manda Thomas
// ============================================================

#pragma once
#include <Arduino.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>
#include <SD.h>
#include "Config.h"
#include "DataModels.h"
#include "WiFiManager.h"
#include "StorageManager.h"

class UpdateManager {
public:
    UpdateManager(WiFiManager& wifi, StorageManager& storage);
    bool checkForUpdates(MapVersion& outVersion);
    bool downloadUpdate(const char* newVersion);

private:
    WiFiManager&    _wifi;
    StorageManager& _storage;
    bool _downloadFile(const char* filename, const char* sdPath);
};

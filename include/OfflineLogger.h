#pragma once

#include <Arduino.h>
#include <SD.h>
#include <ArduinoJson.h>
#include "Config.h"
#include "DataModels.h"

class OfflineLogger {
public:
    void begin();
    bool hasPendingLogs();
    String readLogForUpload();
    void clearLog();
    void logTelemetry(const SystemState& state);
    uint32_t getPendingCount();

private:
    bool _countCached = false;
    uint32_t _cachedCount = 0;

    String _readLog();
    bool _writeLog(JsonArray records);
    void _invalidateCache();
};
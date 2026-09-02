#include "OfflineLogger.h"

namespace {
const char* const LOG_DIRECTORY = "/logs";
const char* const LOG_TEMP_FILE = "/logs/telemetry_log.tmp";
}

void OfflineLogger::begin() {
    if (!SD.exists(LOG_DIRECTORY)) SD.mkdir(LOG_DIRECTORY);
    if (!SD.exists(OFFLINE_LOG_FILE)) {
        File file = SD.open(OFFLINE_LOG_FILE, FILE_WRITE);
        if (file) {
            file.print("[]");
            file.close();
        }
    }
}

String OfflineLogger::_readLog() {
    File file = SD.open(OFFLINE_LOG_FILE, FILE_READ);
    if (!file) return String();
    String content = file.readString();
    file.close();
    return content;
}

bool OfflineLogger::hasPendingLogs() {
    return getPendingCount() > 0;
}

String OfflineLogger::readLogForUpload() {
    return _readLog();
}

void OfflineLogger::clearLog() {
    if (SD.exists(OFFLINE_LOG_FILE)) SD.remove(OFFLINE_LOG_FILE);
    _invalidateCache();
}

uint32_t OfflineLogger::getPendingCount() {
    if (_countCached) return _cachedCount;

    _cachedCount = 0;
    String content = _readLog();
    if (!content.isEmpty()) {
        JsonDocument document;
        if (!deserializeJson(document, content)) {
            JsonArray records = document.as<JsonArray>();
            _cachedCount = records.size();
        }
    }
    _countCached = true;
    return _cachedCount;
}

void OfflineLogger::_invalidateCache() {
    _countCached = false;
    _cachedCount = 0;
}

bool OfflineLogger::_writeLog(JsonArray records) {
    if (SD.exists(LOG_TEMP_FILE)) SD.remove(LOG_TEMP_FILE);
    File temp = SD.open(LOG_TEMP_FILE, FILE_WRITE);
    if (!temp) return false;
    bool ok = serializeJson(records, temp) > 0;
    temp.close();
    if (!ok) {
        if (SD.exists(LOG_TEMP_FILE)) SD.remove(LOG_TEMP_FILE);
        return false;
    }
    if (SD.exists(OFFLINE_LOG_FILE)) SD.remove(OFFLINE_LOG_FILE);
    return SD.rename(LOG_TEMP_FILE, OFFLINE_LOG_FILE);
}

void OfflineLogger::logTelemetry(const SystemState& state) {
    if (!state.sdReady) return;

    String content = _readLog();
    JsonDocument document;
    if (!content.isEmpty() && deserializeJson(document, content)) {
        document.clear();
    }

    JsonArray records = document.as<JsonArray>();
    if (records.isNull()) {
        document.clear();
        records = document.to<JsonArray>();
    }

    if (content.length() >= OFFLINE_LOG_MAX_BYTES) {
        size_t removeCount = records.size() / 5;
        if (removeCount == 0 && records.size() > 0) removeCount = 1;
        for (size_t index = 0; index < removeCount; ++index) {
            records.remove(0);
        }
    }

    JsonObject record = records.add<JsonObject>();
    record["device_id"] = DEVICE_ID;
    record["speed"] = state.speedKmh;
    record["road_name"] = state.currentRoad.name;
    record["speed_limit"] = state.currentRoad.speedLimitKmh;
    record["latitude"] = state.gps.latitude;
    record["longitude"] = state.gps.longitude;
    record["map_version"] = state.mapVersion.local;
    record["has_fix"] = state.gps.hasFix;
    record["satellites"] = state.gps.satellites;
    record["obd_connected"] = state.obdConnected;
    record["hazard"] = state.hazardActive ? state.nearestHazard.type : "";
    record["speeding"] = state.speedingActive;
    record["on_road"] = state.onRoad;
    record["timestamp"] = millis();

    if (_writeLog(records)) {
        _invalidateCache();
        Serial.printf("[Offline] Log written successfully (%lu ms)\n",
                      millis());
    }
}
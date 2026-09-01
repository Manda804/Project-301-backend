// ============================================================
// UpdateManager.cpp — Map Version Check & Download
// ESP32-S2 Road Speed Monitoring System
// ZIT StudyHub | Manda Thomas
// ============================================================

#include "UpdateManager.h"

UpdateManager::UpdateManager(WiFiManager& wifi, StorageManager& storage)
    : _wifi(wifi), _storage(storage) {}

bool UpdateManager::checkForUpdates(MapVersion& out) {
    if (!_wifi.isConnected()) return false;

    JsonDocument req;
    req["device_id"]       = DEVICE_ID;
    req["current_version"] = out.local;
    String body; serializeJson(req, body);

    HTTPClient http;
    http.begin(String(API_BASE_URL) + API_MAP_CHECK_UPDATE);
    http.addHeader("Content-Type", "application/json");
    http.setTimeout(API_TIMEOUT_MS);
    int code = http.POST(body);
    if (code != 200) { http.end(); return false; }
    String resp = http.getString();
    http.end();

    JsonDocument res;
    if (deserializeJson(res, resp)) return false;
    out.updateRequired = res["update_required"] | false;
    strlcpy(out.latest, res["latest_version"] | out.local, sizeof(out.latest));
    Serial.printf("[Update] Required=%d latest=%s\n",
                  out.updateRequired, out.latest);
    return out.updateRequired;
}

bool UpdateManager::downloadUpdate(const char* newVersion) {
    if (!_wifi.isConnected()) return false;

    if (!_downloadFile("roads.json",   SD_TEMP_ROADS))   return false;
    if (!_downloadFile("hazards.json", SD_TEMP_HAZARDS)) {
        SD.remove(SD_TEMP_ROADS); return false;
    }

    auto readAndRemove = [](const char* path) -> String {
        File f = SD.open(path, FILE_READ);
        if (!f) return String();
        String s = f.readString(); f.close();
        SD.remove(path);
        return s;
    };

    String roads   = readAndRemove(SD_TEMP_ROADS);
    String hazards = readAndRemove(SD_TEMP_HAZARDS);
    if (roads.isEmpty() || hazards.isEmpty()) return false;

    SD.remove(SD_ROADS_FILE);
    SD.remove(SD_HAZARDS_FILE);

    return _storage.writeFile(SD_ROADS_FILE,   roads)
        && _storage.writeFile(SD_HAZARDS_FILE, hazards)
        && _storage.writeMapVersion(newVersion);
}

bool UpdateManager::_downloadFile(const char* filename,
                                   const char* sdPath) {
    HTTPClient http;
    http.begin(String(API_BASE_URL) + API_MAP_DOWNLOAD + filename);
    http.setTimeout(30000);
    int code = http.GET();
    if (code != 200) { http.end(); return false; }
    String content = http.getString();
    http.end();
    if (content.isEmpty()) return false;
    return _storage.writeFile(sdPath, content);
}

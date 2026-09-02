// ============================================================
// TelemetryManager.cpp — WebSocket + REST Telemetry
// ESP32-S2 Road Speed Monitoring System
// ZIT StudyHub | Manda Thomas
// ============================================================

#include "TelemetryManager.h"

TelemetryManager* TelemetryManager::_instance = nullptr;

TelemetryManager::TelemetryManager(WiFiManager& wifi)
    : _wifi(wifi), _wsConnected(false)
{ _instance = this; }

void TelemetryManager::beginWebSocket() {
    if (!_wifi.isConnected()) return;
    _ws.begin(WS_HOST, WS_PORT, WS_PATH);
    _ws.onEvent(_wsEvent);
    _ws.setReconnectInterval(2000);
    Serial.printf("[WS] Connecting to ws://%s:%d%s\n",
                  WS_HOST, WS_PORT, WS_PATH);
}

void TelemetryManager::loopWebSocket() { _ws.loop(); }

bool TelemetryManager::sendWsTelemetry(const SystemState& state) {
    if (!_wsConnected) return false;
    String payload = _buildPayload(state);
    bool ok = _ws.sendTXT(payload);
    Serial.printf("[WS] Telemetry %s\n", ok ? "sent" : "failed");
    return ok;
}

bool TelemetryManager::sendRestTelemetry(const SystemState& state) {
    if (!_wifi.isConnected()) return false;
    bool ok = _postJson(API_TELEMETRY_UPLOAD, _buildPayload(state));
    Serial.printf("[REST] Telemetry %s\n", ok ? "OK" : "FAILED");
    return ok;
}

bool TelemetryManager::syncOfflineLogs(const String& jsonArray) {
    if (!_wifi.isConnected()) return false;

    HTTPClient http;
    http.begin(String(API_BASE_URL) + OFFLINE_SYNC_ENDPOINT);
    http.addHeader("Content-Type", "application/json");
    http.setTimeout(30000);
    int code = http.POST(jsonArray);
    http.end();
    Serial.printf("[Telemetry] Sync: HTTP %d\n", code);
    return code == 200 || code == 201;
}

String TelemetryManager::_buildPayload(const SystemState& state) {
    JsonDocument doc;
    doc["device_id"]    = DEVICE_ID;
    doc["device_name"] = DEVICE_NAME;
    doc["speed"]        = state.speedKmh;          // from OBD
    doc["road_name"]    = state.currentRoad.name;
    doc["speed_limit"]  = state.currentRoad.speedLimitKmh;
    doc["latitude"]     = state.gps.latitude;
    doc["longitude"]    = state.gps.longitude;
    doc["map_version"]  = state.mapVersion.local;
    doc["has_fix"]      = state.gps.hasFix;
    doc["satellites"]   = state.gps.satellites;
    doc["obd_connected"]= state.obdConnected;
    doc["hazard"]       = state.hazardActive
                          ? state.nearestHazard.type : "";
    doc["speeding"]     = state.speedingActive;
    doc["on_road"]      = state.onRoad;

    String out;
    serializeJson(doc, out);
    return out;
}

bool TelemetryManager::_postJson(const char* endpoint,
                                  const String& body) {
    HTTPClient http;
    http.begin(String(API_BASE_URL) + endpoint);
    http.addHeader("Content-Type", "application/json");
    http.setTimeout(API_TIMEOUT_MS);
    int code = http.POST(body);
    http.end();
    if (code < 0) return false;
    return (code == 200 || code == 201);
}

void TelemetryManager::_wsEvent(WStype_t type, uint8_t* payload,
                                 size_t length) {
    if (!_instance) return;
    switch (type) {
        case WStype_CONNECTED:
            _instance->_wsConnected = true;
            Serial.println("[WS] Connected");
            break;
        case WStype_DISCONNECTED:
            _instance->_wsConnected = false;
            Serial.println("[WS] Disconnected");
            break;
        case WStype_TEXT:
            Serial.printf("[WS] Rx: %s\n", payload);
            break;
        case WStype_ERROR:
            Serial.println("[WS] Error");
            break;
        default: break;
    }
}

// ============================================================
// TelemetryManager.h — REST + WebSocket Telemetry
// ESP32-S2 Road Speed Monitoring System
// ZIT StudyHub | Manda Thomas
// ============================================================

#pragma once
#include <Arduino.h>
#include <HTTPClient.h>
#include <WebSocketsClient.h>
#include <ArduinoJson.h>
#include "Config.h"
#include "DataModels.h"
#include "WiFiManager.h"

class TelemetryManager {
public:
    TelemetryManager(WiFiManager& wifi);
    void beginWebSocket();
    void loopWebSocket();
    bool sendWsTelemetry(const SystemState& state);
    bool sendRestTelemetry(const SystemState& state);
    bool syncOfflineLogs(const String& jsonArray);
    bool isWsConnected() const { return _wsConnected; }

private:
    WiFiManager&     _wifi;
    WebSocketsClient _ws;
    bool             _wsConnected;

    String _buildPayload(const SystemState& state);
    bool   _postJson(const char* endpoint, const String& body);

    static TelemetryManager* _instance;
    static void _wsEvent(WStype_t type, uint8_t* payload, size_t length);
};

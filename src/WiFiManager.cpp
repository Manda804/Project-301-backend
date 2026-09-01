// ============================================================
// WiFiManager.cpp
// ESP32-S2 Road Speed Monitoring System
// ZIT StudyHub | Manda Thomas
// ============================================================

#include "WiFiManager.h"

WiFiManager::WiFiManager() : _retryCount(0), _lastAttemptMs(0) {}

bool WiFiManager::connectWiFi() {
    if (isConnected()) return true;
    Serial.printf("[WiFi] Connecting to %s", WIFI_SSID);
    WiFi.mode(WIFI_STA);
    WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
    unsigned long start = millis();
    while (WiFi.status() != WL_CONNECTED) {
        if (millis() - start > WIFI_TIMEOUT_MS) {
            Serial.println("\n[WiFi] Timeout");
            _retryCount++;
            _lastAttemptMs = millis();
            return false;
        }
        delay(250);
        Serial.print('.');
    }
    _retryCount = 0;
    Serial.printf("\n[WiFi] Connected. IP: %s\n",
                  WiFi.localIP().toString().c_str());
    return true;
}

bool WiFiManager::checkWiFi() {
    if (isConnected()) return true;
    if (millis() - _lastAttemptMs < WIFI_RECONNECT_INTERVAL_MS) return false;
    if (_retryCount >= WIFI_MAX_RETRIES) {
        if (millis() - _lastAttemptMs <
            (unsigned long)WIFI_RECONNECT_INTERVAL_MS * 4) return false;
        _retryCount = 0;
    }
    return connectWiFi();
}

bool   WiFiManager::isConnected() const { return WiFi.status() == WL_CONNECTED; }
String WiFiManager::localIP()     const { return WiFi.localIP().toString(); }

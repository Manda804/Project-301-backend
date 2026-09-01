// ============================================================
// OBDManager.cpp — OBD-II Speed via Classic Bluetooth
// ESP32 Road Speed Monitoring System
// ZIT StudyHub | Manda Thomas
// ============================================================

#include "OBDManager.h"

OBDManager::OBDManager()
    : _speedKmh(0.0f), _connected(false),
      _lastRequestMs(0), _lastConnectAttemptMs(0)
{}

void OBDManager::begin() {
#if MOCK_OBD_ENABLED
    Serial.println("[OBD] Mock mode — fixed speed");
    _speedKmh  = MOCK_SPEED_KMH;
    _connected = true;
    return;
#endif
    // Master mode — ESP32 initiates the BT connection
    _bt.begin("ESP32-SpeedMonitor", true);
    Serial.println("[OBD] Bluetooth initialised as Master");
    _connectBluetooth();
}

void OBDManager::update() {
#if MOCK_OBD_ENABLED
    return;
#endif

    // If not connected, retry at interval — never blocks
    if (!_connected || !_bt.connected()) {
        _connected = false;
        if (millis() - _lastConnectAttemptMs >= OBD_CONNECT_RETRY_MS) {
            _connectBluetooth();
        }
        return;
    }

    unsigned long now = millis();

    // Request speed PID at fixed interval
    if (now - _lastRequestMs >= OBD_REQUEST_INTERVAL_MS) {
        _lastRequestMs = now;
        _requestSpeed();
    }

    // Read incoming bytes into line buffer
    while (_bt.available()) {
        char c = _bt.read();
        // ELM327 terminates lines with \r, \n, or the > prompt
        if (c == '\r' || c == '\n' || c == '>') {
            if (_rxBuffer.length() > 0) {
                _processBuffer();
                _rxBuffer = "";
            }
        } else {
            _rxBuffer += c;
        }
    }
}

// ── Private ──────────────────────────────────────────────────

bool OBDManager::_connectBluetooth() {
    _lastConnectAttemptMs = millis();
    Serial.printf("[OBD] Scanning for %s...\n", OBD_BT_DEVICE_NAME);

    bool ok = _bt.connect(OBD_BT_DEVICE_NAME);
    if (!ok) {
        Serial.println("[OBD] Connect failed — will retry");
        _connected = false;
        return false;
    }

    Serial.println("[OBD] Bluetooth connected to ELM327");
    delay(500);
    _initELM327();
    return true;
}

void OBDManager::_initELM327() {
    // Lambda to send AT command and flush the response
    auto cmd = [this](const char* c, uint16_t wait = 300) {
        _bt.println(c);
        delay(wait);
        while (_bt.available()) _bt.read();
    };

    cmd("ATZ",   1000);  // reset ELM327
    cmd("ATE0");         // echo off
    cmd("ATL0");         // linefeeds off
    cmd("ATS0");         // spaces off — "410D3C" not "41 0D 3C"
    cmd("ATSP0");        // auto-detect OBD protocol

    _connected = true;
    _rxBuffer  = "";
    Serial.println("[OBD] ELM327 ready");
}

void OBDManager::_requestSpeed() {
    if (!_bt.connected()) { _connected = false; return; }
    _bt.println(OBD_SPEED_PID);
}

void OBDManager::_processBuffer() {
    String resp = _rxBuffer;
    resp.trim();
    resp.toUpperCase();

    // Check for error conditions
    if (resp.indexOf("NO DATA") >= 0 ||
        resp.indexOf("ERROR")   >= 0 ||
        resp.indexOf("UNABLE")  >= 0 ||
        resp.indexOf("STOPPED") >= 0) {
        Serial.printf("[OBD] Error response: %s\n", resp.c_str());
        _connected = false;
        return;
    }

    // Speed response with ATS0 (spaces off): "410D3C"
    if (resp.startsWith("410D")) {
        float speed = _parseSpeedResponse(resp);
        if (speed >= 0.0f) {
            _speedKmh  = speed;
            _connected = true;
            Serial.printf("[OBD] Speed: %.0f km/h\n", _speedKmh);
        }
    }
}

float OBDManager::_parseSpeedResponse(const String& response) {
    // "410D" + 2 hex chars = speed in km/h
    // e.g. "410D3C" → 0x3C = 60 km/h
    int idx = response.indexOf("410D");
    if (idx < 0) return -1.0f;
    idx += 4;
    if (idx + 2 > (int)response.length()) return -1.0f;

    String hexByte = response.substring(idx, idx + 2);
    long val = strtol(hexByte.c_str(), nullptr, 16);
    return (val >= 0 && val <= 255) ? static_cast<float>(val) : -1.0f;
}

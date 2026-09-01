// ============================================================
// GPSManager.cpp — GPS Position (NEO-6M/7M/8M)
// ESP32 Road Speed Monitoring System
// ZIT StudyHub | Manda Thomas
//
// Uses Serial2 with explicit RX/TX pins — same approach as
// the verified test sketch. Serial1 is avoided because its
// default TX (GPIO1) conflicts with the USB serial port.
// ============================================================

#include "GPSManager.h"

GPSManager::GPSManager() : _moduleDetected(false) {}

void GPSManager::begin() {
#if MOCK_GPS_ENABLED
    Serial.println("[GPS] Mock mode — fixed Lusaka coordinates");
    _moduleDetected = true;
    return;
#endif

    // Use Serial2 with explicit pins — matches the verified test sketch
    Serial2.begin(GPS_BAUD, SERIAL_8N1, GPS_RX_PIN, GPS_TX_PIN);
    Serial.printf("[GPS] Serial2 started RX=%d TX=%d @ %d baud\n",
                  GPS_RX_PIN, GPS_TX_PIN, GPS_BAUD);
    Serial.flush();

    // Listen for 2 seconds — NEO-6M streams NMEA immediately
    // on power-up even without a satellite fix.
    // No bytes = module not connected or wrong pins.
    Serial.println("[GPS] Checking for module...");
    Serial.flush();

    unsigned long start     = millis();
    uint32_t      bytesSeen = 0;

    while (millis() - start < 2000) {
        if (Serial2.available()) {
            Serial2.read();
            bytesSeen++;
        }
    }

    if (bytesSeen > 0) {
        _moduleDetected = true;
        Serial.printf("[GPS] Module detected — %lu bytes received\n",
                      (unsigned long)bytesSeen);
    } else {
        _moduleDetected = false;
        Serial.println("[GPS] WARNING: No data from GPS module");
        Serial.println("[GPS] Check: TX→RX crossed? 3V3 power? Baud 9600?");
    }
    Serial.flush();
}

void GPSManager::update() {
#if MOCK_GPS_ENABLED
    return;
#endif
    while (Serial2.available()) {
        char c = Serial2.read();
        _parser.encode(c);

        // Any byte confirms the module is present
        if (!_moduleDetected) {
            _moduleDetected = true;
            Serial.println("[GPS] Module detected during operation");
        }
    }

    // Mirror the test sketch's no-GPS detection:
    // if 5 seconds have passed and fewer than 10 chars processed,
    // warn once — module likely not connected
    static bool warnedNoGps = false;
    if (!warnedNoGps && millis() > 5000
        && _parser.charsProcessed() < 10) {
        Serial.println("[GPS] No GPS detected — check wiring");
        warnedNoGps = true;
    }
}

void GPSManager::read(GPSData& out) {
    out.moduleDetected = _moduleDetected;

#if MOCK_GPS_ENABLED
    out.latitude   = MOCK_LATITUDE;
    out.longitude  = MOCK_LONGITUDE;
    out.altitude   = 1280.0f;
    out.satellites = 7;
    out.hasFix     = true;
    return;
#endif

    if (_parser.location.isValid() && _parser.location.age() < 2000) {
        out.latitude  = _parser.location.lat();
        out.longitude = _parser.location.lng();
        out.hasFix    = true;
    } else {
        // Clear stale coordinates when fix is lost
        out.latitude  = 0.0;
        out.longitude = 0.0;
        out.hasFix    = false;
    }

    if (_parser.altitude.isValid())
        out.altitude = _parser.altitude.meters();
    else
        out.altitude = 0.0f;

    if (_parser.satellites.isValid())
        out.satellites = static_cast<uint8_t>(_parser.satellites.value());
    else
        out.satellites = 0;
}

bool GPSManager::hasFix() const {
#if MOCK_GPS_ENABLED
    return true;
#endif
    return _parser.location.isValid() && _parser.location.age() < 2000;
}

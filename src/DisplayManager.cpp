// ============================================================
// DisplayManager.cpp — ST7789 Dashboard Implementation
// ESP32 Road Speed Monitoring System
// ZIT StudyHub | Manda Thomas
// ============================================================

#include "DisplayManager.h"

DisplayManager::DisplayManager()
    : _tftSPI(HSPI), _tft(&_tftSPI, TFT_CS, TFT_DC, TFT_RST)
{}

bool DisplayManager::begin() {
    _tftSPI.begin(TFT_SCK, -1, TFT_MOSI, TFT_CS);
    _tft.init(TFT_HEIGHT, TFT_WIDTH);
    _tft.setRotation(2);
    _tft.fillScreen(CLR_BACKGROUND);
    showBootScreen();
    return true;
}

// ── Public API ───────────────────────────────────────────────

void DisplayManager::drawDashboard(const SystemState& state) {
    _tft.fillScreen(CLR_BACKGROUND);
    _drawStatusBar(state.wifiConnected, state.wsConnected,
                   state.sdReady, state.obdConnected,
                   state.mapVersion.local, state.offlineMode,
                   state.pendingLogCount);
    _drawSpeedBox(state.speedKmh, state.currentRoad.speedLimitKmh,
                  state.obdConnected);
    _drawRoadBox(state.currentRoad.name, state.currentRoad.speedLimitKmh,
                 state.onRoad, state.nearRoad);
    _drawHazardBox(state.hazardActive, state.nearestHazard.type,
                   state.distanceToHazardM);
    _drawGpsBox(state.gps.moduleDetected, state.gps.hasFix,
                state.gps.satellites, state.gps.latitude,
                state.gps.longitude);
}

void DisplayManager::updateSpeed(float currentKmh, float limitKmh,
                                  bool obdConnected) {
    _tft.fillRect(0, SPEED_BOX_Y, TFT_WIDTH, SPEED_BOX_H, CLR_BACKGROUND);
    _drawSpeedBox(currentKmh, limitKmh, obdConnected);
}

void DisplayManager::updateRoad(const char* roadName, float limitKmh,
                                 bool onRoad, bool nearRoad) {
    _tft.fillRect(0, ROAD_BOX_Y, TFT_WIDTH, ROAD_BOX_H, CLR_BACKGROUND);
    _drawRoadBox(roadName, limitKmh, onRoad, nearRoad);
}

void DisplayManager::updateHazard(bool active, const char* hazardType,
                                   float distanceM) {
    _tft.fillRect(0, HAZARD_BOX_Y, TFT_WIDTH, HAZARD_BOX_H, CLR_BACKGROUND);
    _drawHazardBox(active, hazardType, distanceM);
}

void DisplayManager::updateStatusBar(bool wifi, bool ws, bool sd, bool obd,
                                      const char* mapVersion, bool offlineMode,
                                      uint32_t pendingLogCount) {
    _tft.fillRect(0, STATUS_BAR_Y, TFT_WIDTH, STATUS_BAR_H, CLR_BACKGROUND);
    _drawStatusBar(wifi, ws, sd, obd, mapVersion, offlineMode,
                   pendingLogCount);
}

void DisplayManager::updateGps(bool moduleDetected, bool hasFix,
                                uint8_t satellites, double lat, double lon) {
    _tft.fillRect(0, GPS_BOX_Y, TFT_WIDTH, GPS_BOX_H, CLR_BACKGROUND);
    _drawGpsBox(moduleDetected, hasFix, satellites, lat, lon);
}

void DisplayManager::showBootScreen() {
    _tft.fillScreen(CLR_BACKGROUND);
    _centreText("ZIT StudyHub",  60,  2, CLR_ACCENT);
    _centreText("Speed Monitor", 85,  2, CLR_TEXT_PRIMARY);
    _centreText("v" FIRMWARE_VERSION, 110, 1, CLR_TEXT_SECONDARY);
    _centreText("Initialising...", 150, 1, CLR_TEXT_SECONDARY);
}

void DisplayManager::showErrorScreen(const char* message) {
    _tft.fillScreen(CLR_BACKGROUND);
    _centreText("ERROR",   80,  3, CLR_SPEED_OVER);
    _centreText(message,  130,  1, CLR_TEXT_PRIMARY);
}

void DisplayManager::showMessage(const char* title, const char* body) {
    _tft.fillScreen(CLR_BACKGROUND);
    _centreText(title,  90, 2, CLR_ACCENT);
    _centreText(body,  130, 1, CLR_TEXT_PRIMARY);
}

// ── Private draw helpers ─────────────────────────────────────

void DisplayManager::_drawStatusBar(bool wifi, bool ws, bool sd,
                                     bool obd, const char* ver, bool offlineMode,
                                     uint32_t pendingLogCount) {
    _tft.fillRect(0, STATUS_BAR_Y, TFT_WIDTH, STATUS_BAR_H, CLR_PANEL);
    _tft.setTextSize(1);

    bool syncing = wifi && pendingLogCount > 0;
    bool blinkOn = (millis() / 500) % 2 == 0;
    _tft.setTextColor(offlineMode ? CLR_SPEED_WARN
                     : syncing ? CLR_ACCENT : CLR_SPEED_OK);
    _tft.setCursor(2, 7);
    _tft.print(offlineMode ? "OFFL" : syncing && blinkOn ? "SYNC" : "WiFi");

    _tft.setTextColor(ws ? CLR_SPEED_OK : CLR_TEXT_SECONDARY);
    _tft.setCursor(38, 7);
    _tft.print(ws ? "WS" : "--");

    _tft.setTextColor(sd ? CLR_SPEED_OK : CLR_SPEED_WARN);
    _tft.setCursor(60, 7);
    _tft.print(sd ? "SD" : "SD!");

    _tft.setTextColor(obd ? CLR_SPEED_OK : CLR_SPEED_OVER);
    _tft.setCursor(84, 7);
    _tft.print(obd ? "OBD" : "OBD!");

    char buf[20];
    snprintf(buf, sizeof(buf), "v%s", ver);
    int16_t x = TFT_WIDTH - (strlen(buf) * 6) - 2;
    _tft.setTextColor(CLR_TEXT_SECONDARY);
    _tft.setCursor(x, 7);
    _tft.print(buf);

    _tft.drawFastHLine(0, STATUS_BAR_Y + STATUS_BAR_H - 1,
                       TFT_WIDTH, CLR_BORDER);
}

void DisplayManager::_drawSpeedBox(float current, float limit,
                                    bool obdConnected) {
    uint16_t colour = obdConnected ? _speedColour(current, limit)
                                   : CLR_TEXT_SECONDARY;

    _drawFilledRect(2, SPEED_BOX_Y + 2, TFT_WIDTH - 4, SPEED_BOX_H - 4,
                    CLR_PANEL, colour);

    _tft.setTextSize(1);
    _tft.setTextColor(CLR_TEXT_SECONDARY);
    _tft.setCursor(8, SPEED_BOX_Y + 5);
    _tft.print(obdConnected ? "SPEED (km/h)" : "SPEED — OBD disconnected");

    char speedBuf[8];
    snprintf(speedBuf, sizeof(speedBuf), "%3d",
             obdConnected ? static_cast<int>(current) : 0);
    _tft.setTextSize(5);
    _tft.setTextColor(colour);
    _tft.setCursor(28, SPEED_BOX_Y + 18);
    _tft.print(speedBuf);

    if (limit > 0 && obdConnected) {
        char limitBuf[10];
        snprintf(limitBuf, sizeof(limitBuf), "/%d", static_cast<int>(limit));
        _tft.setTextSize(2);
        _tft.setTextColor(CLR_TEXT_SECONDARY);
        _tft.setCursor(168, SPEED_BOX_Y + 40);
        _tft.print(limitBuf);
    }
}

void DisplayManager::_drawRoadBox(const char* name, float limit,
                                   bool onRoad, bool nearRoad) {
    uint16_t borderCol  = CLR_BORDER;
    uint16_t nameColour = CLR_TEXT_PRIMARY;
    const char* label   = "ROAD";

    if (strcmp(name, "Off-Road") == 0) {
        borderCol  = CLR_SPEED_WARN;
        nameColour = CLR_SPEED_WARN;
        label      = "PROXIMITY";
    } else if (nearRoad) {
        borderCol  = CLR_SPEED_WARN;
        nameColour = CLR_SPEED_WARN;
        label      = "NEAR ROAD";
    }

    _drawFilledRect(2, ROAD_BOX_Y + 2, TFT_WIDTH - 4, ROAD_BOX_H - 4,
                    CLR_PANEL, borderCol);

    _tft.setTextSize(1);
    _tft.setTextColor(CLR_TEXT_SECONDARY);
    _tft.setCursor(8, ROAD_BOX_Y + 5);
    _tft.print(label);

    _tft.setTextSize(2);
    _tft.setTextColor(nameColour);
    _tft.setCursor(8, ROAD_BOX_Y + 18);
    char truncated[20];
    strncpy(truncated, name, 18);
    truncated[18] = '\0';
    _tft.print(truncated);
}

void DisplayManager::_drawHazardBox(bool active, const char* type,
                                     float dist) {
    uint16_t borderCol = active ? CLR_HAZARD : CLR_BORDER;
    uint16_t fillCol   = active ? 0x2000    : CLR_PANEL;

    _drawFilledRect(2, HAZARD_BOX_Y + 2, TFT_WIDTH - 4, HAZARD_BOX_H - 4,
                    fillCol, borderCol);

    _tft.setTextSize(1);
    _tft.setTextColor(CLR_TEXT_SECONDARY);
    _tft.setCursor(8, HAZARD_BOX_Y + 5);
    _tft.print("HAZARD AHEAD");

    if (active) {
        _tft.setTextSize(2);
        _tft.setTextColor(CLR_HAZARD);
        _tft.setCursor(8, HAZARD_BOX_Y + 18);
        char buf[16]; strncpy(buf, type, 15); buf[15] = '\0';
        _tft.print(buf);

        char distBuf[12];
        snprintf(distBuf, sizeof(distBuf), "%.0fm", dist);
        int16_t dx = TFT_WIDTH - (strlen(distBuf) * 12) - 8;
        _tft.setTextColor(CLR_TEXT_PRIMARY);
        _tft.setCursor(dx, HAZARD_BOX_Y + 18);
        _tft.print(distBuf);
    } else {
        _tft.setTextSize(2);
        _tft.setTextColor(CLR_TEXT_SECONDARY);
        _tft.setCursor(8, HAZARD_BOX_Y + 18);
        _tft.print("Clear");
    }
}

void DisplayManager::_drawGpsBox(bool moduleDetected, bool hasFix,
                                   uint8_t satellites, double lat,
                                   double lon) {
    // Border colour reflects state
    uint16_t borderCol = CLR_BORDER;
    if (!moduleDetected)      borderCol = CLR_SPEED_OVER;   // red
    else if (!hasFix)         borderCol = CLR_SPEED_WARN;   // yellow
    else                      borderCol = CLR_SPEED_OK;     // green

    _drawFilledRect(2, GPS_BOX_Y + 2, TFT_WIDTH - 4, GPS_BOX_H - 4,
                    CLR_PANEL, borderCol);

    // ── Row 1: status + satellite count ──────────────────────
    _tft.setTextSize(1);

    if (!moduleDetected) {
        _tft.setTextColor(CLR_SPEED_OVER);
        _tft.setCursor(8, GPS_BOX_Y + 6);
        _tft.print("GPS: NO MODULE");
    } else if (!hasFix) {
        _tft.setTextColor(CLR_SPEED_WARN);
        _tft.setCursor(8, GPS_BOX_Y + 6);
        _tft.print("GPS: SEARCHING");
        char satBuf[12];
        snprintf(satBuf, sizeof(satBuf), "SATS:%d", satellites);
        int16_t x = TFT_WIDTH - (strlen(satBuf) * 6) - 6;
        _tft.setTextColor(CLR_TEXT_SECONDARY);
        _tft.setCursor(x, GPS_BOX_Y + 6);
        _tft.print(satBuf);
    } else {
        _tft.setTextColor(CLR_SPEED_OK);
        _tft.setCursor(8, GPS_BOX_Y + 6);
        _tft.print("GPS: FIX");
        char satBuf[12];
        snprintf(satBuf, sizeof(satBuf), "SATS:%d", satellites);
        int16_t x = TFT_WIDTH - (strlen(satBuf) * 6) - 6;
        _tft.setTextColor(CLR_TEXT_SECONDARY);
        _tft.setCursor(x, GPS_BOX_Y + 6);
        _tft.print(satBuf);
    }

    // ── Row 2: latitude & longitude ──────────────────────────
    // Only show coordinates when there's a valid fix
    _tft.setTextSize(1);
    if (hasFix && moduleDetected) {
        char coordBuf[32];
        // Format: "Lat:-15.4167  Lon:28.2833"
        // Use 4 decimal places — accurate to ~11 metres
        snprintf(coordBuf, sizeof(coordBuf),
                 "%.4f  %.4f", lat, lon);
        _tft.setTextColor(CLR_TEXT_SECONDARY);
        _tft.setCursor(8, GPS_BOX_Y + 20);
        _tft.print(coordBuf);

        // Labels on second line
        _tft.setTextColor(CLR_TEXT_SECONDARY);
        _tft.setCursor(8, GPS_BOX_Y + 32);
        _tft.print("LAT              LON");
    } else {
        // No fix — show placeholder
        _tft.setTextColor(CLR_BORDER);
        _tft.setCursor(8, GPS_BOX_Y + 20);
        _tft.print("---.----  ---.----");
        _tft.setCursor(8, GPS_BOX_Y + 32);
        _tft.print("LAT              LON");
    }
}

// ── Utility helpers ──────────────────────────────────────────

void DisplayManager::_drawFilledRect(int16_t x, int16_t y, int16_t w,
                                      int16_t h, uint16_t fill,
                                      uint16_t border) {
    _tft.fillRoundRect(x, y, w, h, 4, fill);
    _tft.drawRoundRect(x, y, w, h, 4, border);
}

void DisplayManager::_centreText(const char* text, int16_t y,
                                  uint8_t size, uint16_t colour) {
    _tft.setTextSize(size);
    _tft.setTextColor(colour);
    int16_t x = (TFT_WIDTH - (strlen(text) * 6 * size)) / 2;
    _tft.setCursor(x, y);
    _tft.print(text);
}

uint16_t DisplayManager::_speedColour(float current, float limit) {
    if (limit <= 0) return CLR_TEXT_PRIMARY;
    if (current > limit + SPEED_OVER_THRESHOLD_KMH) return CLR_SPEED_OVER;
    if (current > limit - 10.0f)                    return CLR_SPEED_WARN;
    return CLR_SPEED_OK;
}

// ============================================================
// DisplayManager.h — ST7789 TFT Dashboard Interface
// ESP32 Road Speed Monitoring System
// ZIT StudyHub | Manda Thomas
// ============================================================

#pragma once
#include <Arduino.h>
#include <Adafruit_GFX.h>
#include <Adafruit_ST7789.h>
#include <SPI.h>
#include "Config.h"
#include "DataModels.h"

class DisplayManager {
public:
    DisplayManager();
    bool begin();

    void drawDashboard(const SystemState& state);
    void updateSpeed(float currentKmh, float limitKmh, bool obdConnected);
    void updateRoad(const char* roadName, float limitKmh,
                    bool onRoad, bool nearRoad);
    void updateHazard(bool active, const char* hazardType, float distanceM);
    void updateStatusBar(bool wifi, bool ws, bool sd, bool obd,
                         const char* mapVersion, bool offlineMode,
                         uint32_t pendingLogCount);
    void updateGps(bool moduleDetected, bool hasFix,
                   uint8_t satellites, double lat, double lon);

    void showBootScreen();
    void showErrorScreen(const char* message);
    void showMessage(const char* title, const char* body);

private:
    SPIClass        _tftSPI;
    Adafruit_ST7789 _tft;

    // Layout — GPS box is taller to fit lat/lon lines
    static constexpr int16_t STATUS_BAR_Y  = 0;
    static constexpr int16_t STATUS_BAR_H  = 22;
    static constexpr int16_t SPEED_BOX_Y   = 26;
    static constexpr int16_t SPEED_BOX_H   = 74;
    static constexpr int16_t ROAD_BOX_Y    = 104;
    static constexpr int16_t ROAD_BOX_H    = 40;
    static constexpr int16_t HAZARD_BOX_Y  = 148;
    static constexpr int16_t HAZARD_BOX_H  = 44;
    static constexpr int16_t GPS_BOX_Y     = 196;
    static constexpr int16_t GPS_BOX_H     = 44;   // taller for lat/lon

    void _drawStatusBar(bool wifi, bool ws, bool sd, bool obd,
                        const char* ver, bool offlineMode,
                        uint32_t pendingLogCount);
    void _drawSpeedBox(float current, float limit, bool obdConnected);
    void _drawRoadBox(const char* name, float limit,
                      bool onRoad, bool nearRoad);
    void _drawHazardBox(bool active, const char* type, float dist);
    void _drawGpsBox(bool moduleDetected, bool hasFix,
                     uint8_t satellites, double lat, double lon);
    void _drawFilledRect(int16_t x, int16_t y, int16_t w, int16_t h,
                         uint16_t fill, uint16_t border);
    void _centreText(const char* text, int16_t y,
                     uint8_t size, uint16_t colour);
    uint16_t _speedColour(float current, float limit);
};

// ============================================================
// DataModels.h — Shared Data Structures
// ESP32 Road Speed Monitoring System
// ZIT StudyHub | Manda Thomas
// ============================================================

#pragma once
#include <Arduino.h>

// ------------------------------------------------------------
// GPS position data (speed comes from OBD, not GPS)
// ------------------------------------------------------------
struct GPSData {
    double  latitude         = 0.0;
    double  longitude        = 0.0;
    float   altitude         = 0.0f;
    uint8_t satellites       = 0;
    bool    hasFix           = false;
    bool    moduleDetected   = false;  // true if NMEA bytes seen on UART
};

// ------------------------------------------------------------
// Road node & road
// ------------------------------------------------------------
#define MAX_ROAD_NODES  20   // reduced from 32 to save DRAM — sampled evenly by backend

struct RoadNode {
    double latitude;
    double longitude;
};

struct Road {
    uint16_t id;
    char     name[48];
    float    speedLimitKmh;
    RoadNode nodes[MAX_ROAD_NODES];
    uint8_t  nodeCount;
};

// ------------------------------------------------------------
// Hazard
// ------------------------------------------------------------
struct Hazard {
    uint16_t id;
    char     type[32];
    char     description[64];
    double   latitude;
    double   longitude;
    float    radiusM;
};

// ------------------------------------------------------------
// Map version
// ------------------------------------------------------------
struct MapVersion {
    char local[16];
    char latest[16];
    bool updateRequired;
};

// ------------------------------------------------------------
// System state — single source of truth
// ------------------------------------------------------------
struct SystemState {
    // GPS — position only
    GPSData gps;

    // OBD — vehicle speed (from ELM327 Classic Bluetooth)
    float   speedKmh       = 0.0f;
    bool    obdConnected   = false;

    // Road
    Road    currentRoad;
    bool    onRoad         = false;
    bool    nearRoad       = false;
    float   roadDistanceM  = -1.0f;

    // Hazard
    Hazard  nearestHazard;
    float   distanceToHazardM = -1.0f;
    bool    hazardActive      = false;

    // Alerts
    bool    speedingActive = false;

    // Connectivity
    bool    wifiConnected  = false;
    bool    wsConnected    = false;
    bool    sdReady        = false;
    bool    offlineMode    = false;
    uint32_t pendingLogCount = 0;
    unsigned long lastOfflineLogMs = 0;

    // Map
    MapVersion mapVersion;
};

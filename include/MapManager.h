// ============================================================
// MapManager.h — Road Matching & Hazard Detection
// ESP32-S2 Road Speed Monitoring System
// ZIT StudyHub | Manda Thomas
// ============================================================

#pragma once
#include <Arduino.h>
#include "Config.h"
#include "DataModels.h"
#include "StorageManager.h"

class MapManager {
public:
    MapManager(StorageManager& storage);
    void refresh();

    const Road*   findNearestRoad(double lat, double lon, float& outDistM);
    float         findCurrentSpeedLimit(double lat, double lon);
    const Hazard* findNearestHazard(double lat, double lon, float& outDistM);

    static float haversineDistance(double lat1, double lon1,
                                   double lat2, double lon2);
private:
    StorageManager& _storage;
    const Road*     _roads;
    uint16_t        _roadCount;
    const Hazard*   _hazards;
    uint16_t        _hazardCount;

    static float _distanceToSegment(double qLat, double qLon,
                                    double aLat, double aLon,
                                    double bLat, double bLon);
};

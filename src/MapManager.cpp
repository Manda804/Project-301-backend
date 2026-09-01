// ============================================================
// MapManager.cpp — Road Matching & Hazard Detection
// ESP32-S2 Road Speed Monitoring System
// ZIT StudyHub | Manda Thomas
// ============================================================

#include "MapManager.h"
#include <math.h>

static constexpr float ROAD_MATCH_THRESHOLD_M = 200.0f;

MapManager::MapManager(StorageManager& storage)
    : _storage(storage), _roads(nullptr), _roadCount(0),
      _hazards(nullptr), _hazardCount(0)
{ refresh(); }

void MapManager::refresh() {
    _roads   = _storage.getRoads(_roadCount);
    _hazards = _storage.getHazards(_hazardCount);
}

const Road* MapManager::findNearestRoad(double lat, double lon,
                                         float& outDistM) {
    const Road* best     = nullptr;
    float       bestDist = ROAD_MATCH_THRESHOLD_M;

    for (uint16_t i = 0; i < _roadCount; i++) {
        const Road& r = _roads[i];
        if (r.nodeCount < 2) {
            float d = haversineDistance(lat, lon,
                          r.nodes[0].latitude, r.nodes[0].longitude);
            if (d < bestDist) { bestDist = d; best = &r; }
            continue;
        }
        for (uint8_t j = 0; j + 1 < r.nodeCount; j++) {
            float d = _distanceToSegment(lat, lon,
                          r.nodes[j].latitude,   r.nodes[j].longitude,
                          r.nodes[j+1].latitude, r.nodes[j+1].longitude);
            if (d < bestDist) { bestDist = d; best = &r; }
        }
    }
    outDistM = bestDist;
    return best;
}

float MapManager::findCurrentSpeedLimit(double lat, double lon) {
    float dist;
    const Road* r = findNearestRoad(lat, lon, dist);
    return r ? r->speedLimitKmh : 0.0f;
}

const Hazard* MapManager::findNearestHazard(double lat, double lon,
                                              float& outDistM) {
    const Hazard* best     = nullptr;
    float         bestDist = 1e9f;

    for (uint16_t i = 0; i < _hazardCount; i++) {
        float d = haversineDistance(lat, lon,
                      _hazards[i].latitude, _hazards[i].longitude);
        float radius = _hazards[i].radiusM > 0
                       ? _hazards[i].radiusM : HAZARD_WARN_DISTANCE_M;
        if (d <= radius && d < bestDist) { bestDist = d; best = &_hazards[i]; }
    }
    outDistM = best ? bestDist : -1.0f;
    return best;
}

float MapManager::haversineDistance(double lat1, double lon1,
                                     double lat2, double lon2) {
    double dLat = radians(lat2 - lat1);
    double dLon = radians(lon2 - lon1);
    double a = sin(dLat/2)*sin(dLat/2)
             + cos(radians(lat1))*cos(radians(lat2))
             * sin(dLon/2)*sin(dLon/2);
    return static_cast<float>(EARTH_RADIUS_M * 2.0 * atan2(sqrt(a), sqrt(1-a)));
}

float MapManager::_distanceToSegment(double qLat, double qLon,
                                      double aLat, double aLon,
                                      double bLat, double bLon) {
    const double R   = EARTH_RADIUS_M;
    double cosLat    = cos(radians((aLat + bLat) / 2.0));
    double bx = radians(bLon - aLon) * R * cosLat;
    double by = radians(bLat - aLat) * R;
    double qx = radians(qLon - aLon) * R * cosLat;
    double qy = radians(qLat - aLat) * R;
    double len2 = bx*bx + by*by;
    if (len2 < 1.0) return haversineDistance(qLat, qLon, aLat, aLon);
    double t  = constrain((qx*bx + qy*by) / len2, 0.0, 1.0);
    double dx = qx - t*bx, dy = qy - t*by;
    return static_cast<float>(sqrt(dx*dx + dy*dy));
}

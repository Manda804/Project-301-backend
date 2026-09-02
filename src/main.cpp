// ============================================================
// main.cpp — Application Entry Point & Main Loop
// ESP32 Road Speed Monitoring System
// ZIT StudyHub | Manda Thomas
//
// ARCHITECTURE: Display-first, non-blocking, skip-on-fail
// ─────────────────────────────────────────────────────────
// Display is always served first and fastest.
// Every other subsystem skips gracefully on failure —
// nothing can stall or crash the dashboard.
//
// Speed source: OBD-II via ELM327 Classic Bluetooth.
// Position source: GPS (NEO-6M/7M/8M) over UART.
//
// Loop task schedule
// ┌──────────────────────────────────────────┬──────────┐
// │ Task                                     │ Interval │
// ├──────────────────────────────────────────┼──────────┤
// │ 1. Display refresh          (ALWAYS)     │ 200 ms   │
// │ 2. Buzzer tick              (ALWAYS)     │ every    │
// │ 3. OBD read                 (skip if -)  │ 500 ms   │
// │ 4. GPS read + road/hazard   (skip if -)  │ 500 ms   │
// │ 5. WiFi watchdog            (rate-ltd)   │ 15 s     │
// │ 6. WebSocket loop           (skip/noWi)  │ every    │
// │ 7. WS telemetry             (skip/noWS)  │ 2 s      │
// │ 8. REST fallback            (skip/WSup)  │ 30 s     │
// │ 9. Map update               (skip/noWi)  │ 5 min    │
// └──────────────────────────────────────────┴──────────┘
// ============================================================

#include <Arduino.h>
#include <esp_task_wdt.h>   // watchdog control
#include "Config.h"
#include "DataModels.h"
#include "DisplayManager.h"
#include "StorageManager.h"
#include "WiFiManager.h"
#include "MapManager.h"
#include "TelemetryManager.h"
#include "UpdateManager.h"
#include "BuzzerManager.h"
#include "GPSManager.h"
#include "OBDManager.h"
#include "OfflineLogger.h"

// ── Module instances ─────────────────────────────────────────
static DisplayManager   display;
static StorageManager   storage;
static WiFiManager      wifiMgr;
static MapManager       mapMgr(storage);
static TelemetryManager telemetry(wifiMgr);
static UpdateManager    updater(wifiMgr, storage);
static BuzzerManager    buzzer;
static GPSManager       gps;
static OBDManager       obd;
static OfflineLogger    offlineLogger;

// ── Application state ────────────────────────────────────────
static SystemState state;

// ── Task timestamps ──────────────────────────────────────────
static unsigned long lastDisplayMs  = 0;
static unsigned long lastSensorMs   = 0;
static unsigned long lastWsTelMs    = 0;
static unsigned long lastRestTelMs  = 0;
static unsigned long lastMapCheckMs = 0;

// ── Display diff cache ───────────────────────────────────────
static float prevSpeed        = -1.0f;
static float prevLimit        = -1.0f;
static char  prevRoadName[48] = "";
static bool  prevHazardActive = false;
static bool  prevOnRoad       = false;
static bool  prevNearRoad     = false;
static bool  prevWifi         = false;
static bool  prevWs           = false;
static bool  prevSd           = false;
static bool  prevObd          = false;
static bool  prevOffline      = false;
static uint32_t prevPendingLogs = 0;
static bool  prevGpsFix       = false;
static bool  prevGpsModule    = false;
static double prevLat         = 0.0;
static double prevLon         = 0.0;

// ── Helper: print step + flush so serial shows even on crash ─
static void bootStep(const char* msg) {
    Serial.println(msg);
    Serial.flush();
    esp_task_wdt_reset();   // feed watchdog during long init
}

// ── Forward declarations ─────────────────────────────────────
static void taskDisplay();
static void taskOBD();
static void taskSensors();
static void taskWifi();
static void taskWebSocket();
static void taskTelemetry();
static void taskMapUpdate();
static void resetDisplayCache();

// ────────────────────────────────────────────────────────────
// setup
// ────────────────────────────────────────────────────────────
void setup() {
    Serial.begin(115200);
    delay(500);
    Serial.println("\n========================================");
    Serial.println(" ESP32 Road Speed Monitor — Boot");
    Serial.println("========================================");
    Serial.flush();

    // Extend watchdog timeout to 30 s so heavy inits don't
    // trigger a reset. The default is often 5 s which is
    // too short for Bluetooth + WiFi + SD combined.
    esp_task_wdt_init(30, true);
    esp_task_wdt_add(NULL);

    // ── 1. Display ───────────────────────────────────────────
    bootStep("[Boot] 1/7 Starting display...");
    if (!display.begin()) {
        Serial.println("[Boot] FATAL: Display init failed — halting");
        Serial.flush();
        while (true) {
            esp_task_wdt_reset();
            delay(1000);
        }
    }
    bootStep("[Boot] Display OK");
    delay(1000);

    // ── 2. Buzzer ────────────────────────────────────────────
    bootStep("[Boot] 2/7 Starting buzzer...");
    buzzer.begin();
    bootStep("[Boot] Buzzer OK");

    // ── 3. GPS ───────────────────────────────────────────────
    bootStep("[Boot] 3/7 Starting GPS...");
    gps.begin();
    bootStep("[Boot] GPS UART started");

    // ── 4. SD Card ───────────────────────────────────────────
    bootStep("[Boot] 4/7 Mounting SD card...");
    display.showMessage("Storage", "Mounting SD...");
    state.sdReady = storage.initSD();
    offlineLogger.begin();
    if (state.sdReady) {
        bootStep("[Boot] SD OK — loading map data...");
        storage.loadMapVersion(state.mapVersion);
        storage.loadRoadDatabase();
        storage.loadHazardDatabase();
        mapMgr.refresh();
        bootStep("[Boot] Map data loaded");
    } else {
        bootStep("[Boot] SD failed — running without map data");
        display.showMessage("Storage", "SD Failed");
        delay(800);
    }

    // ── 5. OBD Bluetooth ─────────────────────────────────────
    // Initialised LAST before WiFi — BluetoothSerial and WiFi
    // both use the radio and must not init simultaneously.
    // In mock mode this is instant; in real mode it scans BT.
    bootStep("[Boot] 5/7 Starting OBD Bluetooth...");
    display.showMessage("OBD", "Connecting...");
    obd.begin();
    if (obd.isConnected()) {
        bootStep("[Boot] OBD connected");
    } else {
        bootStep("[Boot] OBD not found — will retry in loop");
        display.showMessage("OBD", "Not found - Skipped");
        delay(800);
    }

    // ── 6. WiFi ──────────────────────────────────────────────
    bootStep("[Boot] 6/7 Connecting WiFi...");
    display.showMessage("Network", "Connecting WiFi...");
    state.wifiConnected = wifiMgr.connectWiFi();
    if (state.wifiConnected) {
        bootStep("[Boot] WiFi connected");
    } else {
        bootStep("[Boot] WiFi failed — offline mode");
        display.showMessage("Network", "Offline Mode");
        delay(800);
    }
    state.offlineMode = !state.wifiConnected;

    // ── 7. WebSocket ─────────────────────────────────────────
    bootStep("[Boot] 7/7 Starting WebSocket...");
    if (state.wifiConnected) {
        telemetry.beginWebSocket();
        lastMapCheckMs = 0;
        taskMapUpdate();
        bootStep("[Boot] WebSocket started");
    } else {
        bootStep("[Boot] WebSocket skipped — no WiFi");
    }

    // ── Defaults & final dashboard ───────────────────────────
    strlcpy(state.currentRoad.name, "No Road",
            sizeof(state.currentRoad.name));
    state.currentRoad.speedLimitKmh = 0.0f;

    display.drawDashboard(state);

    bootStep("[Boot] Boot complete — entering main loop");
    Serial.println("========================================\n");
    Serial.flush();
}

// ────────────────────────────────────────────────────────────
// loop
// ────────────────────────────────────────────────────────────
void loop() {
    // Feed watchdog every loop — prevents WDT reset during
    // normal operation if any single loop tick takes > threshold
    esp_task_wdt_reset();

    unsigned long now = millis();

    // ── PRIORITY 1: Display (200 ms, always) ────────────────
    if (now - lastDisplayMs >= 200) {
        lastDisplayMs = now;
        taskDisplay();
    }

    // ── PRIORITY 2: Buzzer (every tick, non-blocking) ────────
    buzzer.update(state);

    // ── PRIORITY 3: OBD + GPS + Road matching (500 ms) ───────
    if (now - lastSensorMs >= 500) {
        lastSensorMs = now;
        taskOBD();
        taskSensors();
    }

    // ── PRIORITY 4: WiFi watchdog ─────────────────────────────
    taskWifi();

    // ── PRIORITY 5: WebSocket keep-alive (every tick) ─────────
    if (state.wifiConnected) {
        taskWebSocket();
    }

    // ── PRIORITY 6: Telemetry ─────────────────────────────────
    taskTelemetry();

    // ── PRIORITY 7: Map update (5 min) ────────────────────────
    if (now - lastMapCheckMs >= MAP_CHECK_INTERVAL_MS) {
        lastMapCheckMs = now;
        taskMapUpdate();
    }
}

// ────────────────────────────────────────────────────────────
// taskDisplay — partial redraw, only changed zones
// ────────────────────────────────────────────────────────────
static void taskDisplay() {
    bool speedChanged  = fabsf(state.speedKmh - prevSpeed) > 0.5f
                      || state.currentRoad.speedLimitKmh != prevLimit
                      || state.obdConnected != prevObd;

    bool roadChanged   = strcmp(state.currentRoad.name, prevRoadName) != 0
                      || state.onRoad   != prevOnRoad
                      || state.nearRoad != prevNearRoad;

    bool hazardChanged = state.hazardActive != prevHazardActive;

    bool statusChanged = state.wifiConnected != prevWifi
                      || state.wsConnected   != prevWs
                      || state.sdReady       != prevSd
                      || state.obdConnected  != prevObd
                      || state.offlineMode   != prevOffline
                      || state.pendingLogCount != prevPendingLogs
                      || state.pendingLogCount > 0;

    if (speedChanged) {
        display.updateSpeed(state.speedKmh,
                            state.currentRoad.speedLimitKmh,
                            state.obdConnected);
        prevSpeed = state.speedKmh;
        prevLimit = state.currentRoad.speedLimitKmh;
        prevObd   = state.obdConnected;
    }
    if (roadChanged) {
        display.updateRoad(state.currentRoad.name,
                           state.currentRoad.speedLimitKmh,
                           state.onRoad, state.nearRoad);
        strlcpy(prevRoadName, state.currentRoad.name, sizeof(prevRoadName));
        prevOnRoad   = state.onRoad;
        prevNearRoad = state.nearRoad;
    }
    if (hazardChanged) {
        display.updateHazard(state.hazardActive,
                             state.nearestHazard.type,
                             state.distanceToHazardM);
        prevHazardActive = state.hazardActive;
    }
    if (statusChanged) {
        display.updateStatusBar(state.wifiConnected, state.wsConnected,
                                state.sdReady, state.obdConnected,
                                state.mapVersion.local, state.offlineMode,
                                state.pendingLogCount);
        prevWifi = state.wifiConnected;
        prevWs   = state.wsConnected;
        prevSd   = state.sdReady;
        prevObd  = state.obdConnected;
        prevOffline = state.offlineMode;
        prevPendingLogs = state.pendingLogCount;
    }

    // GPS box — update when fix state, module state, or coordinates change
    bool gpsChanged = state.gps.hasFix        != prevGpsFix
                   || state.gps.moduleDetected != prevGpsModule
                   || fabs(state.gps.latitude  - prevLat) > 0.0001
                   || fabs(state.gps.longitude - prevLon) > 0.0001;

    if (gpsChanged) {
        display.updateGps(state.gps.moduleDetected, state.gps.hasFix,
                          state.gps.satellites, state.gps.latitude,
                          state.gps.longitude);
        prevGpsFix    = state.gps.hasFix;
        prevGpsModule = state.gps.moduleDetected;
        prevLat       = state.gps.latitude;
        prevLon       = state.gps.longitude;
    }
}

// ────────────────────────────────────────────────────────────
// taskOBD — read vehicle speed, handle disconnection
// ────────────────────────────────────────────────────────────
static void taskOBD() {
    obd.update();
    state.obdConnected = obd.isConnected();
    state.speedKmh     = state.obdConnected ? obd.getSpeedKmh() : 0.0f;
}

// ────────────────────────────────────────────────────────────
// taskSensors — GPS + road/hazard matching
// ────────────────────────────────────────────────────────────
static void taskSensors() {
    gps.update();
    gps.read(state.gps);

    if (!state.sdReady || !state.gps.hasFix) return;

    double lat = state.gps.latitude;
    double lon = state.gps.longitude;

    float roadDist = 0.0f;
    const Road* road = mapMgr.findNearestRoad(lat, lon, roadDist);
    state.roadDistanceM = roadDist;

    if (road && roadDist <= ROAD_ONROAD_THRESHOLD_M) {
        memcpy(&state.currentRoad, road, sizeof(Road));
        state.onRoad   = true;
        state.nearRoad = false;
    } else if (road && roadDist <= ROAD_NEARBY_THRESHOLD_M) {
        memcpy(&state.currentRoad, road, sizeof(Road));
        state.currentRoad.speedLimitKmh = 0.0f;
        state.onRoad   = false;
        state.nearRoad = true;
    } else {
        strlcpy(state.currentRoad.name, "Off-Road",
                sizeof(state.currentRoad.name));
        state.currentRoad.speedLimitKmh = 0.0f;
        state.onRoad   = false;
        state.nearRoad = false;
    }

    state.speedingActive = state.onRoad
                        && state.obdConnected
                        && state.currentRoad.speedLimitKmh > 0.0f
                        && state.speedKmh >
                           state.currentRoad.speedLimitKmh
                           + SPEED_OVER_THRESHOLD_KMH;

    float hazDist = -1.0f;
    const Hazard* haz = mapMgr.findNearestHazard(lat, lon, hazDist);
    if (haz) {
        memcpy(&state.nearestHazard, haz, sizeof(Hazard));
        state.distanceToHazardM = hazDist;
        state.hazardActive      = true;
    } else {
        state.hazardActive      = false;
        state.distanceToHazardM = -1.0f;
    }
}

// ────────────────────────────────────────────────────────────
// taskWifi
// ────────────────────────────────────────────────────────────
static void taskWifi() {
    bool wasConnected   = state.wifiConnected;
    state.wifiConnected = wifiMgr.checkWiFi();
    if (state.wifiConnected && !wasConnected) {
        Serial.println("[WiFi] Restored — restarting WebSocket");
        telemetry.beginWebSocket();
        lastMapCheckMs = 0;
        taskMapUpdate();
    }
}

// ────────────────────────────────────────────────────────────
// taskWebSocket
// ────────────────────────────────────────────────────────────
static void taskWebSocket() {
    telemetry.loopWebSocket();
    state.wsConnected = telemetry.isWsConnected();
}

// ────────────────────────────────────────────────────────────
// taskTelemetry — WS primary (2 s), REST fallback (30 s)
// ────────────────────────────────────────────────────────────
static void taskTelemetry() {
    unsigned long now = millis();
    state.offlineMode = !state.wifiConnected;

    if (state.offlineMode) {
        if (state.sdReady
            && now - state.lastOfflineLogMs >= OFFLINE_LOG_INTERVAL_MS) {
            offlineLogger.logTelemetry(state);
            state.lastOfflineLogMs = now;
            state.pendingLogCount = offlineLogger.getPendingCount();
        }
        return;
    }

    if (offlineLogger.hasPendingLogs()) {
        if (now - state.lastOfflineLogMs >= 5000) {
            state.lastOfflineLogMs = now;
            bool synced = telemetry.syncOfflineLogs(
                offlineLogger.readLogForUpload());
            if (synced) {
                offlineLogger.clearLog();
                state.pendingLogCount = 0;
                Serial.println("[Offline] Sync successful - log cleared");
            } else {
                state.pendingLogCount = offlineLogger.getPendingCount();
                Serial.println("[Offline] Sync failed - will retry");
            }
        }
        return;
    }

    if (state.wsConnected
        && now - lastWsTelMs >= WS_TELEMETRY_INTERVAL_MS) {
        if (telemetry.sendWsTelemetry(state)) lastWsTelMs = now;
        return;
    }

    if (!state.wsConnected
        && state.wifiConnected
        && now - lastRestTelMs >= TELEMETRY_INTERVAL_MS) {
        if (telemetry.sendRestTelemetry(state)) lastRestTelMs = now;
    }
}

// ────────────────────────────────────────────────────────────
// taskMapUpdate
// ────────────────────────────────────────────────────────────
static void taskMapUpdate() {
    if (!state.wifiConnected || !state.sdReady) return;

    if (!updater.checkForUpdates(state.mapVersion)) return;

    display.showMessage("Update", "Downloading...");
    bool ok = updater.downloadUpdate(state.mapVersion.latest);

    if (ok) {
        storage.loadRoadDatabase();
        storage.loadHazardDatabase();
        storage.loadMapVersion(state.mapVersion);
        mapMgr.refresh();
        buzzer.beep(300);
        display.showMessage("Update", "Map Updated!");
    } else {
        display.showMessage("Update", "Failed");
    }

    delay(1500);
    display.drawDashboard(state);
    resetDisplayCache();
}

// ────────────────────────────────────────────────────────────
// resetDisplayCache
// ────────────────────────────────────────────────────────────
static void resetDisplayCache() {
    prevSpeed     = -1.0f;
    prevLimit     = -1.0f;
    strlcpy(prevRoadName, "", sizeof(prevRoadName));
    prevHazardActive = !state.hazardActive;
    prevWifi         = !state.wifiConnected;
    prevWs           = !state.wsConnected;
    prevSd           = !state.sdReady;
    prevObd          = !state.obdConnected;
    prevOffline      = !state.offlineMode;
    prevPendingLogs  = state.pendingLogCount == 0 ? 1 : 0;
    prevGpsFix       = !state.gps.hasFix;
    prevGpsModule    = !state.gps.moduleDetected;
    prevLat          = 0.0;
    prevLon          = 0.0;
}

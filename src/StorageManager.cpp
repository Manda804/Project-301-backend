// ============================================================
// StorageManager.cpp — SD Card & JSON Database
// ESP32 Road Speed Monitoring System
// ZIT StudyHub | Manda Thomas
//
// SD CARD TROUBLESHOOTING NOTES
// ──────────────────────────────
// Most SD card failures on ESP32 come from one of these:
//
// 1. SPI bus conflict — TFT and SD sharing the same bus/pins.
//    Fix: dedicated SPIClass(VSPI) for SD, SPIClass(HSPI) for TFT.
//
// 2. Wrong CS pin — SD.begin(CS) must match your wiring exactly.
//    Fix: SD_CS defined in Config.h, double-check the wire.
//
// 3. SPI frequency too high — some cards won't init above 4 MHz.
//    Fix: SD_SPI_FREQ set to 4000000 in Config.h for safe init.
//
// 4. SD card not FAT32 — ESP32 SD library only supports FAT32.
//    Fix: format the card as FAT32 on your PC before use.
//
// 5. Card not seated / bad contact — most common physical cause.
//    Fix: remove, clean contacts, reseat firmly.
//
// 6. Power supply — SD cards draw surge current on init.
//    Fix: power from 3V3, add 100µF capacitor across VCC/GND
//    on the SD module if init randomly fails.
//
// 7. Missing /maps directory — SD.open() silently fails if the
//    parent directory doesn't exist.
//    Fix: initSD() creates /maps automatically if absent.
// ============================================================

#include "StorageManager.h"

StorageManager::StorageManager()
    : _sdSPI(VSPI),   // VSPI — separate from TFT's HSPI bus
      _ready(false), _roadCount(0), _hazardCount(0)
{}

// ────────────────────────────────────────────────────────────
// initSD — mount with retry and detailed diagnostics
// ────────────────────────────────────────────────────────────
bool StorageManager::initSD() {
    // Initialise the dedicated VSPI bus with explicit pins.
    // MISO = SD_MISO, SCK = SD_SCK, MOSI = SD_MOSI, SS = SD_CS
    _sdSPI.begin(SD_SCK, SD_MISO, SD_MOSI, SD_CS);

    // Pull CS high explicitly before init — some modules need this
    pinMode(SD_CS, OUTPUT);
    digitalWrite(SD_CS, HIGH);
    delay(10);

    // Attempt mount with explicit SPI instance and safe frequency
    // SD.begin(cs, spi, frequency, mountpoint, maxFiles)
    if (!SD.begin(SD_CS, _sdSPI, SD_SPI_FREQ)) {
        Serial.println("[SD] ERROR: SD.begin() failed");
        Serial.println("[SD] Check: card seated? FAT32 format? CS pin correct?");
        Serial.printf("[SD] CS=%d SCK=%d MOSI=%d MISO=%d freq=%lu\n",
                      SD_CS, SD_SCK, SD_MOSI, SD_MISO,
                      (unsigned long)SD_SPI_FREQ);
        _ready = false;
        return false;
    }

    // Verify card is actually detected
    if (!_verifyCard()) {
        _ready = false;
        return false;
    }

    // Ensure /maps directory exists
    if (!SD.exists("/maps")) {
        if (SD.mkdir("/maps")) {
            Serial.println("[SD] Created /maps directory");
        } else {
            Serial.println("[SD] WARNING: Could not create /maps");
        }
    }

    _ready = true;
    return true;
}

// ────────────────────────────────────────────────────────────
// loadRoadDatabase
// ────────────────────────────────────────────────────────────
bool StorageManager::loadRoadDatabase() {
    if (!_ready) {
        Serial.println("[SD] loadRoadDatabase skipped — SD not ready");
        return false;
    }

    String raw = _readFile(SD_ROADS_FILE);
    if (raw.isEmpty()) {
        Serial.printf("[SD] ERROR: %s not found or empty\n", SD_ROADS_FILE);
        return false;
    }

    // JsonDocument (ArduinoJson v7) allocates on heap as needed
    // Parses the road data while leaving enough heap for WiFi, WebSocket, OBD
    JsonDocument doc;
    DeserializationError err = deserializeJson(doc, raw);
    if (err) {
        Serial.printf("[SD] roads.json parse error: %s\n", err.c_str());
        Serial.printf("[SD] Free heap: %d bytes\n", ESP.getFreeHeap());
        return false;
    }

    _roadCount = 0;
    for (JsonObject r : doc["roads"].as<JsonArray>()) {
        if (_roadCount >= MAX_ROADS) {
            Serial.println("[SD] MAX_ROADS reached — truncating");
            break;
        }
        Road& road         = _roads[_roadCount];
        road.id            = r["id"].as<uint16_t>();
        road.speedLimitKmh = r["speed_limit"].as<float>();
        road.nodeCount     = 0;
        strlcpy(road.name, r["name"] | "Unknown", sizeof(road.name));

        for (JsonObject n : r["nodes"].as<JsonArray>()) {
            if (road.nodeCount >= MAX_ROAD_NODES) break;
            road.nodes[road.nodeCount].latitude  = n["lat"].as<double>();
            road.nodes[road.nodeCount].longitude = n["lon"].as<double>();
            road.nodeCount++;
        }
        _roadCount++;
    }

    Serial.printf("[SD] Loaded %d roads\n", _roadCount);
    return _roadCount > 0;
}

// ────────────────────────────────────────────────────────────
// loadHazardDatabase
// ────────────────────────────────────────────────────────────
bool StorageManager::loadHazardDatabase() {
    if (!_ready) {
        Serial.println("[SD] loadHazardDatabase skipped — SD not ready");
        return false;
    }

    String raw = _readFile(SD_HAZARDS_FILE);
    if (raw.isEmpty()) {
        Serial.printf("[SD] ERROR: %s not found or empty\n", SD_HAZARDS_FILE);
        return false;
    }

    JsonDocument doc;
    DeserializationError err = deserializeJson(doc, raw);
    if (err) {
        Serial.printf("[SD] hazards.json parse error: %s\n", err.c_str());
        return false;
    }

    _hazardCount = 0;
    for (JsonObject h : doc["hazards"].as<JsonArray>()) {
        if (_hazardCount >= MAX_HAZARDS) {
            Serial.println("[SD] MAX_HAZARDS reached — truncating");
            break;
        }
        Hazard& haz   = _hazards[_hazardCount];
        haz.id        = h["id"].as<uint16_t>();
        haz.latitude  = h["lat"].as<double>();
        haz.longitude = h["lon"].as<double>();
        haz.radiusM   = h["radius"] | HAZARD_WARN_DISTANCE_M;
        strlcpy(haz.type,        h["type"]        | "Hazard", sizeof(haz.type));
        strlcpy(haz.description, h["description"] | "",       sizeof(haz.description));
        _hazardCount++;
    }

    Serial.printf("[SD] Loaded %d hazards\n", _hazardCount);
    return _hazardCount > 0;
}

// ────────────────────────────────────────────────────────────
// loadMapVersion
// ────────────────────────────────────────────────────────────
bool StorageManager::loadMapVersion(MapVersion& out) {
    strlcpy(out.local, "0.0.0.0.0", sizeof(out.local));
    if (!_ready) return false;

    String raw = _readFile(SD_VERSION_FILE);
    if (raw.isEmpty()) {
        Serial.printf("[SD] %s not found\n", SD_VERSION_FILE);
        return false;
    }

    JsonDocument doc;
    if (deserializeJson(doc, raw)) return false;
    strlcpy(out.local, doc["version"] | "0.0.0.0.0", sizeof(out.local));
    Serial.printf("[SD] Map version: %s\n", out.local);
    return true;
}

// ────────────────────────────────────────────────────────────
// Accessors
// ────────────────────────────────────────────────────────────
const Road* StorageManager::getRoads(uint16_t& c) const {
    c = _roadCount; return _roads;
}
const Hazard* StorageManager::getHazards(uint16_t& c) const {
    c = _hazardCount; return _hazards;
}

// ────────────────────────────────────────────────────────────
// writeFile
// ────────────────────────────────────────────────────────────
bool StorageManager::writeFile(const char* path, const String& content) {
    if (!_ready) return false;

    // Ensure parent directory exists before writing
    String p = String(path);
    int slash = p.lastIndexOf('/');
    if (slash > 0) {
        String dir = p.substring(0, slash);
        if (!SD.exists(dir.c_str())) SD.mkdir(dir.c_str());
    }

    File f = SD.open(path, FILE_WRITE);
    if (!f) {
        Serial.printf("[SD] Cannot open %s for write\n", path);
        return false;
    }
    size_t written = f.print(content);
    f.close();

    Serial.printf("[SD] Wrote %d bytes to %s\n", written, path);
    return written == content.length();
}

bool StorageManager::writeMapVersion(const char* v) {
    char buf[64];
    snprintf(buf, sizeof(buf), "{\"version\":\"%s\"}", v);
    return writeFile(SD_VERSION_FILE, String(buf));
}

// ────────────────────────────────────────────────────────────
// Private helpers
// ────────────────────────────────────────────────────────────
String StorageManager::_readFile(const char* path) {
    if (!SD.exists(path)) {
        Serial.printf("[SD] File not found: %s\n", path);
        return String();
    }
    File f = SD.open(path, FILE_READ);
    if (!f || f.isDirectory()) {
        Serial.printf("[SD] Cannot open: %s\n", path);
        return String();
    }
    String s = f.readString();
    f.close();
    return s;
}

bool StorageManager::_verifyCard() {
    // Use SD.exists() as a basic card presence check —
    // arduino-libraries/SD does not expose cardType()/cardSize().
    // If SD.begin() succeeded and the root is accessible, the card is good.
    File root = SD.open("/");
    if (!root) {
        Serial.println("[SD] Cannot open root — card not accessible");
        return false;
    }
    root.close();
    Serial.println("[SD] Card OK — root directory accessible");
    return true;
}

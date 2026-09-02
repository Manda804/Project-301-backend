// ============================================================
// Config.h — Global Configuration & Pin Definitions
// ESP32 Road Speed Monitoring System
// ZIT StudyHub | Manda Thomas
// ============================================================

#pragma once

// ------------------------------------------------------------
// DEVICE IDENTITY
// ------------------------------------------------------------
#define DEVICE_ID               "ESP32-001"
#define DEVICE_NAME             "ESP32_ 01"
#define FIRMWARE_VERSION        "1.0.0"

// ------------------------------------------------------------
// WIFI CREDENTIALS
// ------------------------------------------------------------
#define WIFI_SSID               "THOMAS"
#define WIFI_PASSWORD           "12345678"
#define WIFI_TIMEOUT_MS         10000
#define WIFI_MAX_RETRIES        5
#define WIFI_RECONNECT_INTERVAL_MS  15000

// ------------------------------------------------------------
// BACKEND API
// Set API_BASE_URL to your laptop's actual local IP.
// Find it with: ipconfig (Windows) or ifconfig (Linux/Mac)
// Run Django with: python manage.py runserver 0.0.0.0:8000
// ------------------------------------------------------------
#define API_BASE_URL            "http://192.168.127.184:8000"
#define API_TELEMETRY_UPLOAD    "/api/telemetry/upload/"
#define API_MAP_CHECK_UPDATE    "/api/maps/check-update/"
#define API_MAP_DOWNLOAD        "/api/maps/download/"
#define API_TIMEOUT_MS          10000
#define OFFLINE_LOG_FILE        "/logs/telemetry_log.json"
#define OFFLINE_LOG_MAX_BYTES   512000
#define OFFLINE_LOG_INTERVAL_MS 10000
#define OFFLINE_SYNC_ENDPOINT   "/api/telemetry/batch-upload/"

// WebSocket — Django ASGI /ws/telemetry/
#define WS_HOST                 "192.168.127.184"
#define WS_PORT                 8000
#define WS_PATH                 "/ws/telemetry/"

// ------------------------------------------------------------
// TFT DISPLAY PINS (ST7789 240x240) — HSPI bus
// NOTE: breakout "SCL" = SPI clock  → TFT_SCK
//       breakout "SDA" = SPI data   → TFT_MOSI
// Backlight (BLK) wired directly to 3V3 — no GPIO needed.
// ------------------------------------------------------------
#define TFT_CS              12
#define TFT_DC              2
#define TFT_RST             15
// #define TFT_BL           -1   // Not used — BLK wired to 3V3
#define TFT_MOSI            14   // → breakout "SDA"
#define TFT_SCK             18   // → breakout "SCL"
#define TFT_WIDTH           240
#define TFT_HEIGHT          240

// ------------------------------------------------------------
// SD CARD PINS — dedicated SPIClass instance (VSPI)
// Plain ESP32 has HSPI and VSPI.
// TFT uses HSPI. SD uses VSPI. Completely separate — no conflict.
//
// Wiring:
//   SD VCC  → 3V3
//   SD GND  → GND
//   SD CS   → pin 34  (SD_CS)
//   SD MOSI → pin 32  (SD_MOSI)
//   SD MISO → pin 33  (SD_MISO)
//   SD SCK  → pin 35  (SD_SCK)
// ------------------------------------------------------------
#define SD_CS               13
#define SD_MOSI             26
#define SD_MISO             27
#define SD_SCK              25

// SD SPI frequency — start low (4 MHz) for reliable init,
// can raise to 20 MHz after card is confirmed working
#define SD_SPI_FREQ         4000000

// ------------------------------------------------------------
// GPS MODULE PINS (UART — NEO-6M/7M/8M)
// Cross TX/RX: GPS TX → ESP RX, GPS RX → ESP TX
// Power from 3V3. First fix takes 30-60s outdoors.
// ------------------------------------------------------------
#define GPS_RX_PIN          16
#define GPS_TX_PIN          17
#define GPS_BAUD            9600

// ------------------------------------------------------------
// BUZZER PIN (active buzzer — driven HIGH to sound)
// ------------------------------------------------------------
#define BUZZER_PIN          4

#define BUZZER_SPEED_DURATION_MS    200
#define BUZZER_HAZARD_DURATION_MS   500
#define BUZZER_SPEED_INTERVAL_MS    1000
#define BUZZER_HAZARD_INTERVAL_MS   3000

// ------------------------------------------------------------
// OBD-II — Classic Bluetooth (ELM327 adapter)
// Plain ESP32 has built-in Classic Bluetooth — no HC-05 needed.
// BluetoothSerial connects directly to the ELM327 adapter.
// ------------------------------------------------------------
#define OBD_BT_DEVICE_NAME      "OBDII"   // must match your adapter's BT name
#define OBD_BT_PIN              "1234"    // pairing PIN (usually 1234 or 0000)
#define OBD_SPEED_PID           "010D"
#define OBD_REQUEST_INTERVAL_MS 500
#define OBD_CONNECT_RETRY_MS    5000

// ------------------------------------------------------------
// DISPLAY COLOURS (RGB565)
// ------------------------------------------------------------
#define CLR_BACKGROUND      0x0000
#define CLR_PANEL           0x1082
#define CLR_ACCENT          0x07FF
#define CLR_TEXT_PRIMARY    0xFFFF
#define CLR_TEXT_SECONDARY  0xC618
#define CLR_SPEED_OK        0x07E0
#define CLR_SPEED_WARN      0xFFE0
#define CLR_SPEED_OVER      0xF800
#define CLR_HAZARD          0xFD20
#define CLR_BORDER          0x4208

// ------------------------------------------------------------
// SD CARD FILE PATHS
// ------------------------------------------------------------
#define SD_ROADS_FILE       "/maps/roads.json"
#define SD_HAZARDS_FILE     "/maps/hazards.json"
#define SD_VERSION_FILE     "/maps/version.json"
#define SD_TEMP_ROADS       "/maps/roads_tmp.json"
#define SD_TEMP_HAZARDS     "/maps/hazards_tmp.json"

// ------------------------------------------------------------
// TIMING & THRESHOLDS
// ------------------------------------------------------------
#define TELEMETRY_INTERVAL_MS       30000
#define WS_TELEMETRY_INTERVAL_MS    2000
#define MAP_CHECK_INTERVAL_MS       300000
#define HAZARD_WARN_DISTANCE_M      300.0f
#define SPEED_OVER_THRESHOLD_KMH    5.0f

// ------------------------------------------------------------
// ROAD PROXIMITY THRESHOLDS
// ------------------------------------------------------------
#define ROAD_ONROAD_THRESHOLD_M     50.0f
#define ROAD_NEARBY_THRESHOLD_M     150.0f

// ------------------------------------------------------------
// GEOGRAPHIC CONSTANTS
// ------------------------------------------------------------
#define EARTH_RADIUS_M              6371000.0

// ------------------------------------------------------------
// MOCK GPS  — set false when real module is wired up
// ------------------------------------------------------------
#define MOCK_GPS_ENABLED    false 
#define MOCK_LATITUDE       -15.4167
#define MOCK_LONGITUDE      28.2833

// ------------------------------------------------------------
// MOCK OBD  — set false when real OBD adapter is connected
// ------------------------------------------------------------
#define MOCK_OBD_ENABLED    true
#define MOCK_SPEED_KMH      60.0f

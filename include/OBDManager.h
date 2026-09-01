// ============================================================
// OBDManager.h — OBD-II Speed via Classic Bluetooth (ELM327)
// ESP32 Road Speed Monitoring System
// ZIT StudyHub | Manda Thomas
//
// Uses BluetoothSerial (Classic BT SPP) to connect directly
// to an ELM327 OBD-II adapter over Bluetooth.
// Plain ESP32 has Classic Bluetooth built in — no HC-05 needed.
//
// Speed PID: SAE J1979 010D — 1 byte response in km/h.
// ============================================================

#pragma once
#include <Arduino.h>
#include <BluetoothSerial.h>
#include "Config.h"
#include "DataModels.h"

class OBDManager {
public:
    OBDManager();
    void  begin();
    void  update();
    float getSpeedKmh() const { return _speedKmh; }
    bool  isConnected() const { return _connected; }

private:
    BluetoothSerial _bt;
    float           _speedKmh;
    bool            _connected;
    unsigned long   _lastRequestMs;
    unsigned long   _lastConnectAttemptMs;
    String          _rxBuffer;

    bool  _connectBluetooth();
    void  _initELM327();
    void  _requestSpeed();
    void  _processBuffer();
    float _parseSpeedResponse(const String& response);
};

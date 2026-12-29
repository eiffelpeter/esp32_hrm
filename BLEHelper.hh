#ifndef BLEHelper_h
#define BLEHelper_h

#include <Arduino.h>
#include <BLE.h> // v4.0 單一 include，取代 BLEDevice.h / BLEServer.h / BLEUtils.h / BLEUUID.h

class BLEHelper
{
public:
  BLEHelper();
  void setup();
  void notifyHeartRate(unsigned int heartRate);
  void notifyBatteryLevel(uint8_t level);
  volatile bool connected = false; // 由 BLE task 寫入、loop() 讀取

private:
  BLECharacteristic _measurementCharacteristics;
  BLECharacteristic _sensorLocationCharacteristics;
  BLECharacteristic _controlPointCharacteristics;
  BLECharacteristic _batteryLevelCharacteristics;
  void startAdvertising();
};

#endif

#include "BLEHelper.hh"

#include "esp_mac.h" // For esp_read_mac

static const BLEUUID hrmServiceId((uint16_t)0x180D);
static const BLEUUID deviceInformationServiceId((uint16_t)0x180A);
static const BLEUUID batteryLevelServiceId((uint16_t)0x180F);

static const BLEUUID heartRateMeasurementId((uint16_t)0x2A37);
static const BLEUUID bodySensorLocationId((uint16_t)0x2A38);
static const BLEUUID firmwareRevisionId((uint16_t)0x2A26);
static const BLEUUID hardwareRevisionId((uint16_t)0x2A27);
static const BLEUUID manufacturerNameId((uint16_t)0x2A29);
static const BLEUUID batteryLevelId((uint16_t)0x2A19);

BLEHelper::BLEHelper()
{
}

void BLEHelper::setup()
{
    uint8_t mac[6];
    esp_read_mac(mac, ESP_MAC_BT); // Read the Bluetooth MAC address

    char deviceName[30];
    snprintf(deviceName, sizeof(deviceName), "HRM_%02X%02X%02X", mac[3], mac[4], mac[5]);

    BTStatus status = BLE.begin(deviceName);
    if (!status) {
        Serial.printf("BLE.begin failed: %s\n", status.toString());
        return;
    }

    BLEServer server = BLE.createServer();

    server.onConnect([this](BLEServer &s, const BLEConnInfo &conn) {
        Serial.println("onConnect");
        connected = true;
    });
    server.onDisconnect([this](BLEServer &s, const BLEConnInfo &conn, uint8_t reason) {
        Serial.printf("onDisconnect, reason: 0x%02X\n", reason);
        connected = false;
    });
    server.advertiseOnDisconnect(true); // 斷線後自動重新廣播

    BLEService hrmService = server.createService(hrmServiceId);

    // Heart Rate Measurement：只有 Notify，CCCD (0x2902) 會自動建立
    _measurementCharacteristics = hrmService.createCharacteristic(
        heartRateMeasurementId, BLEProperty::Notify, BLEPermission::None);

    // Characteristic User Description (0x2901)
    _measurementCharacteristics.setDescription("Demo fake bpm");

    // Body Sensor Location
    /*
    0x00 Other
    0x01 Chest
    0x02 Wrist
    0x03 Finger
    0x04 Hand
    0x05 Ear Lobe
    0x06 Foot
    0x07-0xFF Reserved for Future Use*/
    const uint8_t sensorLocationValue[1] = { 0x01 }; // Chest
    _sensorLocationCharacteristics = hrmService.createCharacteristic(
        bodySensorLocationId, BLEProperty::Read, BLEPermission::ReadOpen);
    _sensorLocationCharacteristics.setValue(sensorLocationValue, 1);

    // Device Information Service - Did not help by it self.
    BLEService deviceInformationService = server.createService(deviceInformationServiceId);
    // 注意：一定要包成 String()。直接傳 "1.2.3" 會多送一個結尾的 '\0'。
    BLECharacteristic firmware = deviceInformationService.createCharacteristic(
        firmwareRevisionId, BLEProperty::Read, BLEPermission::ReadOpen);
    firmware.setValue(String("1.2.3"));
    BLECharacteristic hardware = deviceInformationService.createCharacteristic(
        hardwareRevisionId, BLEProperty::Read, BLEPermission::ReadOpen);
    hardware.setValue(String("4.5.6"));
    BLECharacteristic manufacturer = deviceInformationService.createCharacteristic(
        manufacturerNameId, BLEProperty::Read, BLEPermission::ReadOpen);
    manufacturer.setValue(String("JHT"));

  //  BLEService batteryLevelService = server.createService(batteryLevelServiceId);
  //  _batteryLevelCharacteristics = batteryLevelService.createCharacteristic(
  //      batteryLevelId, BLEProperty::Read | BLEProperty::Notify, BLEPermission::ReadOpen);

    status = server.start(); // v4.0 必要：建立完所有 service 後、廣播前呼叫
    if (!status) {
        Serial.printf("server.start failed: %s\n", status.toString());
        return;
    }

    startAdvertising();

    Serial.print("ESP32 BLE MAC Address: ");
    Serial.println(BLE.getAddress().toString());
}

void BLEHelper::startAdvertising()
{
    BLEAdvertising advertising = BLE.getAdvertising();

    advertising.addServiceUUID(hrmServiceId);

    // If this line is left out, nrfConnect will show duplicated services.
    // (v4.0 的 minPreferred 預設就是 0，不需要再呼叫 setMinPreferred)
    advertising.setScanResponse(false);

    BTStatus status = BLE.startAdvertising();
    if (!status) {
        Serial.printf("startAdvertising failed: %s\n", status.toString());
    }
}

void BLEHelper::notifyHeartRate(unsigned int heartRate)
{
    /*
    Field #1 - Flags (byte)
        Bit 0   - Heart Rate Value Format
                    0 = uint8
                    1 = uint16
        Bit 1-2 - Sensor Contact Status
                    0 - Sensor Contact feature is not supported in the current connection
                    1 - Sensor Contact feature is not supported in the current connection
                    2 - Sensor Contact feature is supported, but contact is not detected
                    3 - Sensor Contact feature is supported and contact is detected
        Bit 3   - Energy Expended Status
                    0 = Energy Expended field is not present
                    1 = Energy Expended field is present. Units: kilo Joules
        Bit 4   - RR-Interval bit
                    0 = RR-Interval values are not present.
                    1 = One or more RR-Interval values are present.
        Bit 5-7 - Reserved
    Field #2 - Heart Rate Measurement Value (uint8)
    Field #3 - Heart Rate Measurement Value (uint16)
    Field #4 - Energy Expended (uint16)
    Field #5 - RR-Interval (uint16)
    */

    // Flags = Format uint16
    const uint8_t flags = 0b00000001;

    // Flags + Heart rate (uint16) = 3 bytes
    uint8_t value[3] = { flags, 0, 0 };

    value[1] = heartRate & 0xFF;
    value[2] = (heartRate >> 8) & 0xFF;

    _measurementCharacteristics.setValue(value, sizeof(value));
    _measurementCharacteristics.notify();
}

void BLEHelper::notifyBatteryLevel(uint8_t level)
{
    if (!_batteryLevelCharacteristics) {
        return; // Battery Service 目前沒有建立
    }
    _batteryLevelCharacteristics.setValue(&level, 1);
    _batteryLevelCharacteristics.notify();
}

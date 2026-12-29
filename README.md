## important: esp32 BLE Library Migration from v3.x to v4.0
`https://docs.espressif.com/projects/arduino-esp32/en/latest/migration_guides/3.x_to_4.0.html#ble`  
`https://github.com/espressif/arduino-esp32/blob/master/libraries/BLE/MIGRATION.md`  

## Install Arduino IDE 2.3.6
[link](https://www.arduino.cc/en/software/)  

## Add esp32 Board and build
1. File -> Preferences -> Additional boards manager URLs -> `https://espressif.github.io/arduino-esp32/package_esp32_index.json`  
2. Boards manager -> search `esp32` by espressif systems -> install 4.0.0 
3. Select board `DOIT ESP32 DEVKIT V1` or `ESP32S3 Dev Module`
4. Verify then Upload  
5. Open `nRF Toolbox` to connect by `HRM_xxxxxx`  

## Demo on nRF Toolbox
![IMAGE ALT TEXT HERE](./img/IMG_9004.JPG)  

## Reference
[link](https://github.com/rikard-engstrom/esp32-ble-hrm-garmin.git)  

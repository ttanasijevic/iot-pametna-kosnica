# home-security-esp32

![Device schema](./schema/schema.png)

## Prerequisites

Before building the project, make sure you have the following installed:

- **ESP-IDF v6.1** — Espressif IoT Development Framework.
- **Visual Studio Code** with the ESP-IDF extension (if using VS Code).
- **ESP32-S3 development board** connected to your computer via USB.

### Verify the ESP-IDF installation

To check your ESP-IDF version, run:

`idf.py --version`

If you are using a Linux distro, first activate the environment with:

`. $HOME/esp/esp-idf/export.sh`

## Build

1. In VS Code in ***detect*** field choose the USB port where your ESP32-S3 is attached (e.g. /dev/ttyACM0).
2. In the next field (default value is esp32) choose **esp32s3**, and when prompted, use **ESP32-S3 chip (via builtin USB/JTAG)** option
	 If using the CLI:
	 
	`idf.py set-target esp32s3`

3. Click on the **build icon** 🔧 to build the project
	 If using the CLI:
	 
   `idf.py build`
   
## Flash

1. Click the **flash icon** ⚡ in order to flash the firmware (the device has to be connected to your computer)
	 If using the CLI:
	 
   `idf.py -p /dev/ttyACM0 flash`
   
2. Monitor serial communication clicking on **monitor icon** 🖥️
	If using the CLI:
	
   `idf.py -p /dev/ttyACM0 monitor`

If you get OpenOCD server error make sure you're flashing via UART. Go to ESP-IDF extension; on the left panel under Advanced, choose Flash with UART.

## Menuconfig

1. Start menuconfig through ESP-IDF extension (in Advanced menu) or using cli: 
`idf.py menuconfig`
2. Navigate to **WiFi Manager Configuration** and enter SSID and password of your network (the project won't build unless SSID and password are set)
3. From the main menu navigate to **Component config/ ESP System Settings/ Main task stack size** and set the stack size to 8192 (the default stack size is too small once WiFi is used and can cause stack overflow)
4. From the main menu navigate to **Partition table/ Single factory app, no OTA** and choose **Single factory app (large), no OTA** (the default factory partition is too small for the current firmware)
3. Press Q to quit and Y to save the changes

## Add mqtt dependency
`idf.py add-dependency "espressif/mqtt^1.0.0"`

## Run MQTT broker
`docker run -d \`
`  --name emqx \`
`  -p 1883:1883 \`
`  -p 8083:8083 \`
`  -p 18083:18083 \`
`  --restart unless-stopped \`
`  emqx/emqx:latest`
  
  http://localhost:18083

  ## Bluetooth settings in menuconfig
1. Start menuconfig through ESP-IDF extension (in Advanced menu) or using cli: 
`idf.py menuconfig`
2. From the main menu navigate to **Component config/ Bluetooth**, enable **Bluetooth**, and set **Host** to **NimBLE - BLE only**
3. From the main menu navigate to **Component config/ Wi-Fi** and enable **Software controls WiFi/Bluetooth coexistence** (required for stable simultaneous Wi-Fi and BLE operation over the shared antenna)
4. Press Q to quit and Y to save the changes

## Test BLE via nRF Connect app

1. Install **nRF Connect for Mobile** (available on Android and iOS) and enable Bluetooth on your phone.
2. Reset or power on the ESP32-S3 board.
3. Within the time window you set (60s is default), open **nRF Connect** and tap **Scan**.
4. Locate **`ESP32S3_BLE`** in the list of nearby devices and tap **Connect**.
5. Expand the custom GATT service (**`Unknown Service`**, UUID: `0xABF0`).
6. Next to the characteristic with UUID **`0xABF1`**, tap the **upward arrow icon (Write)**.
7. Select **UTF-8 String** (or **Text**) as the data format, enter a test message (e.g., `ping`), and tap **Send**.
8. Verify in the serial monitor (`idf.py monitor`) that the message was received:
   `I (xxxx) BLE_WINDOW: Primljena poruka preko BLE (4 bajtova): ping`
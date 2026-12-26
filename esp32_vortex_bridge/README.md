# ESP32-S3 Vortex BLE Discovery Logger

Starter firmware project for investigating the Prodigy Vortex Air Rower Bluetooth protocol, before building an EXR-compatible bridge.

## Hardware / toolchain

- ESP32-S3-DevKitC-1
- ESP-IDF 6.0.1
- ESP-IDF's NimBLE host stack

## Current phase: BLE scan and discovery

This starter scans nearby BLE advertisements and prints:

- device address and address type
- RSSI
- advertised name (if present)
- advertised service UUIDs

It does **not** connect to the rower, decode workout values, or emulate a rower for EXR yet. Those depend on discovering the Vortex's actual BLE protocol and the services EXR expects.

## Build

From an ESP-IDF command prompt:

```sh
cd esp32_vortex_bridge
idf.py set-target esp32s3
idf.py menuconfig
idf.py build
idf.py -p COMx flash monitor
```

In menuconfig, enable Bluetooth and the NimBLE host stack if they are not already enabled in your ESP-IDF configuration.

## Discovery procedure

1. Power on the Vortex console and keep it close to the ESP32.
2. Flash and run the scanner.
3. Record the console's advertised name, address, RSSI, and UUIDs.
4. Repeat with the console off to distinguish it from other nearby BLE devices.
5. Share the serial log; next step is to connect to the identified device and enumerate GATT services/characteristics, then capture notifications while rowing.

## Planned development

1. Scan and identify the rower.
2. Connect and enumerate GATT.
3. Log characteristic reads/notifications during a workout and identify payloads.
4. Implement an ESP32 BLE peripheral exposing the service(s) EXR needs.
5. Validate EXR connection and live metric forwarding.

BLE bridging is protocol emulation rather than a transparent radio repeater: the ESP32 will need to act as a GATT client to the rower and as a GATT server to EXR.

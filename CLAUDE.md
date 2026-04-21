# Auto Strap Cutter Timer

## Project Overview

An ESP32-based industrial automation controller for a **timer-controlled automatic strap cutting machine**, built with PlatformIO and the Arduino framework. Part of the Aqua in Air APP Projects suite.

## Hardware

- **MCU**: ESP32 DOIT DevKit V1
- **Outputs**: 6 relay outputs (cutting actuators/motors)
- **Inputs**: 4 digital inputs (sensors/switches)
- **Display**: OLED display (SSD1306 128x64 via Adafruit GFX)
- **LED**: NeoPixel LEDs for status indication
- **Temperature**: MAX6675 thermocouple (likely for hot-wire or heated blade cutter)

## Software Architecture

- **Framework**: Arduino + FreeRTOS on ESP32
- **Storage**: SPIFFS filesystem for config and data persistence
- **RTOS Tasks**:
  - Task1 (Core 0): MQTT/ThingsBoard communication loop
  - Task2 (Core 1): Main logic function
  - Task3 (Core 1): Data collector function
- **Mutex**: `xMutex_dataTB` protects shared ThingsBoard data

## Connectivity

- **Cloud**: ThingsBoard IoT platform via MQTT (`PubSubClient`)
- **Local Web**: Async web server + WebSocket for browser-based control/config (`ESPAsyncWebServer`)
- **Time**: NTP client for real-time clock sync
- **Config mode**: Toggleable AP/config mode, stored in SPIFFS

## LED Status Indicators (NeoPixel)

| State | Pattern |
|---|---|
| TB connected + WiFi OK | Rainbow |
| WiFi OK, TB unreachable | `pixel_server_unreacheble` |
| WiFi OK, no IP | `pixel_no_ip` |
| No WiFi | `pixel_noWifi` |
| Config mode active | `pixel_configEn` |

## Key Libraries

| Library | Purpose |
|---|---|
| ArduinoJson 6.21.4 | JSON config/data serialization |
| Adafruit SSD1306 | OLED display driver |
| ESPAsyncWebServer | Async HTTP + WebSocket server |
| NTPClient | Network time sync |
| Adafruit NeoPixel | RGB LED control |
| PubSubClient | MQTT for ThingsBoard |
| MAX6675 | Thermocouple temperature reading |

## Source Files

| File | Purpose |
|---|---|
| `main.cpp` | Entry point, RTOS task setup, WiFi/LED status loop |
| `ConfigManager` | Load/save config and data to SPIFFS |
| `Task_functions` | `logic_function()` and `collector_fn()` task bodies |
| `TimerSW` | Software timer abstraction |
| `clockConfig` | NTP / RTC clock configuration |
| `oled_display` | OLED UI rendering |
| `web_server` | HTTP server routes |
| `web_socket` | WebSocket handlers |
| `tbBroker` | ThingsBoard MQTT communication |
| `pixelx` | NeoPixel LED patterns |
| `pinsx.h` | Pin definitions |
| `typex.h` | Shared type/struct definitions |
| `statments.h` | Global variable declarations |

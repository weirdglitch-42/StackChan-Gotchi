# Technology Context - StackChan-Gotchi

## Firmware Stack
| Technology | Version | Purpose |
|-----------|---------|---------|
| **ESP-IDF** | v5.5.4 | MCU framework (WiFi, BLE, FreeRTOS, NVS, FATFS) |
| **Mooncake** | (bundled) | App lifecycle management, logging macros |
| **StackChan HAL** | (bundled) | Board abstraction: display, touch, servos, LEDs |
| **LVGL** | (bundled) | UI framework for display rendering |
| **NimBLE** | (ESP-IDF) | Bluetooth LE stack (host-side) |
| **CMake + Ninja** | (ESP-IDF) | Build system |

### Key ESP-IDF Components Used
- `esp_wifi` - WiFi init, promiscuous mode, channel switching
- `esp_http_server` - HTTP server in CONFIG mode
- `nvs_flash` - Persistent key-value storage
- `wear_levelling` + `FATFS` - Flash filesystem partition
- `esp_timer` - Periodic scanning timers
- FreeRTOS tasks - Concurrent scanning operations

## Server Stack
| Technology | Version | Purpose |
|-----------|---------|---------|
| **Go** | 1.22+ | Server runtime |
| **GoFrame v2** | v2.x | Web framework (MVC, REST, WebSocket) |
| **MySQL** | (via GoFrame ORM) | Database |
| **Make** | | Build system |

## App Stack
| Technology | Version | Purpose |
|-----------|---------|---------|
| **Dart** | 3.x | App language |
| **Flutter** | 3.x | Cross-platform UI |
| **Riverpod** | (check pubspec.yaml) | State management |
| **pub.dev** | | Dependency management |

## Remote Stack
| Technology | Version | Purpose |
|-----------|---------|---------|
| **ESP-IDF** | v5.x | MCU framework |
| **ESP-NOW** | (ESP-IDF) | Low-latency device-to-device protocol |

## Development Environment
- **OS**: Windows 11
- **Shell**: CMD (Windows batch `.bat` files) - NOT PowerShell or Git Bash
- **IDE**: Visual Studio Code
- **Git**: Remote at `origin: https://github.com/weirdglitch-42/StackChan-Gotchi.git`

## Hardware Constraints (M5Stack CoreS3 + StackChan Robot Body)
| Parameter | Value |
|-----------|-------|
| MCU | ESP32-S3 (Xtensa LX7 dual-core, 240MHz) |
| Flash | 16MB (SPI, QSPI) |
| PSRAM | 8MB (Octal SPI) |
| Display | 2.0" TFT, 320x240 (ST7789, SPI3) |
| Touch | FT6336 capacitive (I2C, addr 0x38) |
| Storage | ~2MB Flash FATFS (SD card UNAVAILABLE) |
| WiFi | 2.4GHz b/g/n |
| BLE | Bluetooth 5.0 LE (NimBLE) |
| Servos | 2x SCS feedback servos (UART1, GPIO 6/7, SCSCL protocol, 1MHz baud) |
| Robot LEDs | 12x RGB (PY32 IO Expander on I2C, pin 13) |
| Main Unit LEDs | 2x WS2812B (GPIO 21) |
| Battery | 550mAh Li-Po (in robot body) |
| Sensors | IMU, IR, NFC, dual MEMS mics, GC0308 camera |

## Critical Constraints
1. **SD Card Unavailable**: Hardware pin conflict (LCD and microSD share SPI3 pins 35/36/37)
2. **Flash FATFS Only**: ~2MB for all persistent file storage
3. **WiFi Must Stay Running**: Don't constantly start/stop WiFi stack
4. **No Arduino APIs**: Use ESP-IDF APIs directly
5. **ESP-IDF v5.5.4 Required**: Specific version lock

## Build Commands
```batch
# Build firmware
cd firmware
idf.py build

# Flash to device
idf.py -p COM8 flash monitor

# Clean build
clean_build.bat

# Flash
flash.bat
```

## Key File Paths
```
firmware/main/
├── apps/app_gotchi/      - Main UI/mode handling (~900 lines)
├── gotchi/               - Core OOP manager classes
│   ├── gotchi.cpp/h     - Core API (~350 lines)
│   ├── mode.cpp/h       - ModeInfo table
│   ├── mode_manager.cpp/h
│   ├── wifi_scanner.cpp/h
│   ├── handshake_parser.cpp/h
│   ├── deauth_manager.cpp/h
│   ├── ble_scanner.cpp/h
│   ├── network_db.cpp/h
│   ├── xp_system.cpp/h
│   ├── achievement_system.cpp/h
│   ├── gps.cpp/h
│   ├── rogue_manager.cpp/h
│   ├── web_manager.cpp/h
│   └── storage.cpp/h
└── hal/board/
    └── stackchan.cc      - Board init, touch controller
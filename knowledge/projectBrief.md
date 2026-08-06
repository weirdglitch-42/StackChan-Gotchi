# Project Brief - StackChan-Gotchi

## Project Identity
- **Name**: StackChan-Gotchi
- **Version**: 1.4.0
- **Repository**: `origin: https://github.com/weirdglitch-42/StackChan-Gotchi.git`
- **Latest Commit**: `de06b0e487c02c8150f9956939e58fad66d6dffe`

## Core Goal
Create an engaging WiFi/BLE reconnaissance companion for M5Stack CoreS3 robot (StackChan) that combines Tamagotchi-like gamification with Pwnagotchi-style network scanning, uniquely leveraging StackChan's robot capabilities—expressive face, head movement, and neon lights.

## Hardware Target
- **Device**: M5Stack CoreS3 (ESP32-S3, 16MB Flash, 8MB PSRAM)
- **Optional**: GPS-BDS Unit on UART2 (PORT.C)

## Inspiration Sources
- [pwnagotchi](https://github.com/evilsocket/pwnagotchi) - Original security "gotchi" for rPi
- [M5PORKCHOP](https://github.com/0ct0sec/M5PORKCHOP) - Gamification, XP system, multiple modes
- [M5Gotchi](https://github.com/Devsur11/M5Gotchi) - Pwnagotchi UI, auto mode, web interface

## Project Scope

### Components
| Component | Path | Language | Framework | Purpose |
|-----------|------|----------|-----------|---------|
| **Firmware** | `firmware/` | C++ (C++17) | ESP-IDF v5.5.4 + Mooncake | CoreS3 robot firmware |
| **Server** | `server/` | Go | GoFrame v2 | Backend API server |
| **App** | `app/` | Dart | Flutter | Mobile companion app |
| **Remote** | `remote/` | C | ESP-IDF + ESP-NOW | Remote control firmware |

### Key Features
- WiFi beacon frame capture (promiscuous mode, channel hopping 1-13)
- EAPOL handshake capture and parsing
- BLE device scanning via NimBLE
- **42-level XP system** with robot-themed titles and secret levels
- Achievement system (37 achievements with XP rewards)
- Prestige system (+10% XP multiplier per level)
- 9 operational modes (IDLE, SCOUT, HUNT, WARDIVE, SPECTRUM, BLE-SCAN, ROGUE, CONFIG, STATS)
- GPS support for wardriving
- Web config portal (AP mode at 192.168.4.1)
- Full OOP architecture with manager classes

### Constraints
- SD card permanently unavailable (CoreS3 hardware pin conflict)
- Flash FATFS storage only (~2MB)
- Windows CMD build environment
- ESP-IDF APIs only (no Arduino wrappers)

## Legal
This tool is for educational and security research purposes only. Only test networks you own or have explicit permission to test.
# Changelog - StackChan-Gotchi

## [Unreleased] - 2026-06-11
### Changed
- **BLE scanner init**: Removed `startBleServer()` call — no more GATT server conflict during BLE GAP scanning
- **HTTP server stack**: Increased from 4KB to 8KB for stability
- **WiGLE upload buffer**: Now uses PSRAM via `heap_caps_malloc()` for large CSV files
- **WiFi active scan**: Removed dead `startScan()`/`stopScan()` methods (blocking, never called — all modes use passive sniff)
- **Logging format**: Fixed broken `{}` printf format in app_gotchi.cpp
- **Random seeding**: Uses `esp_random()` instead of `GetHAL().millis()`

### Fixed
- **Handshake count persistence**: `_handshakesCaptured` now saved/loaded to NVS — no longer lost on restart
- **Daily challenge parser**: Replaced fragile pipe-delimited string parsing with proper struct array

### Added
- **BLE scan duration**: `startScan(durationMs)` now accepts configurable scan duration (default 30s)
- **Network list pagination**: `/api/stats` now includes `networksTotal` field and sends up to 20 networks (was 10)

## [1.5.0] - 2026-05-22
### Added
- **HOME_NET Mode**: 10th operational mode for uploading data over home WiFi (STA mode with EventGroup-based WiFi connection tracking, cyan neon lights)
- **WiGLE Upload**: Full implementation from stub -- HTTP POST with Basic auth (base64 API key), proper WiGLE CSV format (MAC,SSID,AuthMode,FirstSeen,Channel,RSSI,CurrentLatitude,CurrentLongitude,AltitudeMeters,AccuracyMeters,Type)
- **WPA-Sec Upload**: Handshake file upload to WPA-Sec via HTTP
- **Silent Mode**: Config flag (`silentMode`) that disables servo torque on startup for quiet operation
- **WARDIVE Auto-Save**: Networks with valid GPS coordinates auto-saved to wardrive.csv every 30 seconds with BSSID deduplication (std::set<uint64_t>)
- **Config Web UI**: Expanded with WiGLE/WPA-Sec API key fields, home SSID/password, neon brightness slider, head speed selector
- **BLE Device Names**: Now stored and displayed in NetworkDatabase
- **Config JSON**: Now uses ArduinoJson for robust parsing of full config objects (with fallback to simple string extraction)
- **Startup Mode**: Applies `defaultMode` from config on init (instead of always starting in SCOUT)

### Changed
- **Handshake Parser Rewrite**: Complete rewrite to 802.11-2020 spec for EAPOL-Key frame parsing; proper 4-way handshake message identification (M1-M4) via keyInfo bit fields; ANonce/SNonce/MIC extraction at correct offsets
- **XP Timing Fix**: Changed uptime XP and network XP from modulo-based to elapsed-time tracking to prevent XP loss during lag
- **HUNT Mode**: Channel dwell time increased from 200ms to 3000ms for better handshake capture
- **WARDIVE CSV**: Now includes WiGLE-compatible header row (written on first save); improved format with AuthMode, altitude, accuracy fields
- **BLE Prompt**: WiGLE CSV now includes `AuthMode` field (default: WPA2)
- **Flash FATFS**: `max_files` increased from 5 to 10 for concurrent file operations

### Fixed
- **WiFi Deinit**: Added `esp_wifi_deinit()` in HUNT, ROGUE, and CONFIG mode stop sequences to prevent stale state between mode transitions
- **Config Task**: Fixed config mode shutdown -- task now self-deletes via polling loop instead of external `vTaskDelete()`, preventing invalid handle crashes
- **GPS Pins**: Corrected to GPIO 17 (TX) and 18 (RX) matching hardware specification
- **GPS Baud**: Changed from 9600 to 115200
- **Unused Variables**: Removed unused `board` variable in `hal_bridge.cc` and `_tag` constant
- **ROGUE Logging**: Cleaned up BSSID logging format
- **`f_unlink` Migration**: Replaced legacy FatFS `f_unlink()` with POSIX `unlink()` for consistency

### Upgraded
- 17 files changed, 647 insertions, 142 deletions

## [1.4.0] - 2026-06
### Changed
- **Major OOP Refactoring**: Split monolithic gotchi.cpp (~1875 lines) into encapsulated manager classes
- Created ModeManager, WifiScanner, HandshakeParser, DeauthManager, BLEScanner, NetworkDatabase
- Centralized mode behavior in ModeInfo static table
- Code reduction: ~990 lines saved (core ~350 lines)

### Added
- ModeInfo table pattern for centralized mode definitions
- Manager class architecture for all scanning/logic domains

## [1.3.0] - 2026-05
### Added
- XP system expanded from 8 to 42 levels with robot-themed titles
- Secret levels: Level 41 "Marvin" (prestige 1+), Level 42 "Deep Thought" (prestige 2+)
- Level 40 "Enigma" with hints at secret levels
- Prestige system (+10% XP multiplier per prestige)
- 37 achievements with XP rewards (hybrid system)
- Daily challenges with streak tracking
- Enhanced STATS page with discovery/progress/system sections
- Level-specific idle quotes (Enigma, Marvin, Deep Thought)
- Web API `/api/stats` endpoint with full JSON stats

## [1.2.0] - 2026-04
### Added
- ROGUE mode: Educational beacon spam on channel 6
- CONFIG mode: WiFi AP "StackChan-Config" at 192.168.4.1
- WebManager class: HTTP server, web UI, network selector
- RogueManager class: Beacon spam with NVS persistence
- Deauth integrated into HUNT mode
- GPS data captured with handshakes

### Changed
- BLE scanning fixed (NimBLE properly initialized)
- GPS coordinates displayed in stats

## [1.1.0] - 2026-03
### Added
- EAPOL handshake capture (+25 XP per handshake)
- BLE device scanning via NimBLE
- GPS support via UART2 (GPS-BDS Unit)
- Flash FATFS storage (~2MB partition)
- Heap monitoring display
- Mode-specific avatar emotions
- Visual stats (signal bars, network count)
- Idle dialogue system with robot phrases

### Changed
- XP/Level system (8 levels with robot-themed names)
- Dynamic neon lights (speed up with more networks)
- Dynamic head movement (faster with more networks)

### Fixed
- Touch interaction for mode cycling
- Long-press CONFIG mode entry

## [1.0.0] - 2026-02
### Added
- Initial release
- WiFi beacon frame capture (promiscuous mode)
- Channel hopping (1-13, prioritizes 1/6/11)
- On-screen stats display
- Mode cycling: SCOUT, HUNT, WARDIVE, SPECTRUM, BLE-SCAN
- XP persistence to NVS
- Neon light indicators per mode
- Head movement via servos
- Auto-start in SCOUT mode

---

## Memory Bank Changelog

### 2026-05-22
#### Added
- Changelog entry `[1.5.0]` for HOME_NET, WiGLE/WPA-Sec uploads, handshake parser rewrite, silent mode, config expansion
- Updated `progress.md` mode count from 9 to 10, marked WiGLE/WPA-Sec uploads as done, updated pending task list
- Updated `activeContext.md` with sliding window entry summarizing all 11 changes in the diff

### 2026-05-19
#### Added
- Initialized memory-bank/ with all 7 core files
  - `projectBrief.md` - Project identity, scope, constraints
  - `productContext.md` - User experience, game loop, target users
  - `systemPatterns.md` - Architecture diagrams, design patterns
  - `techContext.md` - Technology stacks, build commands, constraints
  - `activeContext.md` - Current focus, recent events, next steps
  - `progress.md` - Feature completion status, known issues
  - `changelog.md` - This file

- Created `.clinerules/project-conventions.md`
  - Multi-component architecture conventions
  - OOP naming patterns (PascalCase classes, camelCase methods, snake_case files)
  - ModeInfo table, RAII, FreeRTOS patterns
  - Go server conventions (GoFrame MVC)
  - Flutter app conventions (Riverpod)

- Created `.clinerules/hardware-constraints.md`
  - CoreS3 platform specifications
  - SD card pin conflict documentation
  - Memory constraints (PSRAM, Flash FATFS)
  - WiFi/BLE constraints
  - GPIO pin assignments
  - Build system constraints

#### Changed
- Updated `.clinerules/sequential-thinking.md` with Section 7 (StackChan-Gotchi guidance)
- Updated `.clinerules/temporal-memory-bank.md` with project-specific context pointers

### 2026-05-19 (later): Hardware Verification Against Official Docs
#### Fixed
- **Corrected servo specification**: 2x SCS feedback servos on **UART1 (GPIO 6=TX, 7=RX)** with SCSCL protocol at 1MHz baud — NOT PWM on PB1/PB2
- **Corrected LED specification**: Robot body has **12x RGB LEDs via PY32 IO Expander on I2C (pin 13)** — NOT 2x WS2812B on GPIO 21. CoreS3 main unit has 2x WS2812B on GPIO 21 for internal LEDs
- **Added missing robot body peripherals**: 550mAh Li-Po battery, IR transceiver, NFC module, 3-zone head touch panel, dual MEMS microphones, I2S amplifier, GC0308 camera
- **Added CoreS3 main unit details**: AXP2101 PMIC, BM8563 RTC, 6-axis IMU
- **Added UART assignments**: UART1 (servos @ 1MHz baud), UART2 (GPS module)
- **Added PY32 IO Expander pin map**: Pin 0 = servo power (VM EN), Pin 13 = RGB LED data
- **Verified SD card pin conflict**: LCD (SPI3) and microSD (SDSPI) share pins 35/36/37 — hardware limitation, no fix exists

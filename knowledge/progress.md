# Progress - StackChan-Gotchi

## What Works (All Verified ✅)

### Core Scanning
- WiFi beacon frame capture (promiscuous mode)
- Channel hopping (1-13, prioritizes 1/6/11)
- EAPOL handshake detection and capture
- BLE device scanning via NimBLE
- GPS NMEA parsing via UART2 (optional GPS-BDS Unit)

### Modes (10 total)
| Mode | Status | Description |
|------|--------|-------------|
| IDLE | ✅ | Idle with idle dialogue |
| SCOUT | ✅ | Passive scanning, no TX |
| HUNT | ✅ | Active WiFi monitoring, deauth + handshakes |
| WARDIVE | ✅ | Wardriving with GPS logging (auto-save with dedup) |
| SPECTRUM | ✅ | Channel analysis |
| BLE-SCAN | ✅ | BLE device scanning (names stored) |
| ROGUE | ✅ | Educational beacon spam (OWN networks only!) |
| CONFIG | ✅ | Web config portal (AP: StackChan-Config, 192.168.4.1) |
| STATS | ✅ | Achievements, challenges, progress display |
| HOME_NET | ✅ | Upload wardrive.csv to WiGLE + handshakes to WPA-Sec via home WiFi |

### Gamification
- 42-level XP system with robot-themed titles
- Level 40 "Enigma" (hints at secrets)
- Level 41 "Marvin" (secret - requires prestige 1+)
- Level 42 "Deep Thought" (secret - requires prestige 2+)
- Prestige system (+10% XP multiplier per prestige)
- 37 achievements with XP rewards (hybrid system)
- Daily challenges with streak tracking
- XP sources: networks, handshakes, channels, BLE devices, uptime
- Mode multipliers: WARDIVE (1.5x), SPECTRUM (1.2x), SCOUT (0.8x)

### Robot Integration
- Dynamic avatar emotions per mode
- Head movement speed responds to activity/network count
- Neon light indicators color-coded by mode
- Touch interaction for mode cycling
- Touch pauses robot motion
- Idle dialogue with level-specific quotes

### Storage & Persistence
- NVS for XP/level/achievements/config
- Flash FATFS (~2MB) for networks JSON, wardrive CSVs, handshake captures
- SD card code graceful fallback (hardware unavailable)
- Config JSON expanded: silentMode, homeSSID, homePassword, WiGLE/WPA-Sec API keys, display settings

### UI & API
- On-screen stats display (networks, XP, level, GPS, heap)
- Speech bubbles showing mode name
- Enhanced STATS page with discovery/progress/system sections
- Web API `/api/stats` with full JSON stats
- CONFIG mode HTTP server with network selector for ROGUE mode

### Architecture
- Clean OOP architecture with manager classes
- ModeManager, WifiScanner, HandshakeParser, DeauthManager, BLEScanner, NetworkDatabase
- Centralized ModeInfo table
- gotchi.cpp: ~350 lines (down from ~1875)
- All modes functioning correctly

## What's Left To Build

### Priority 1: Essential
- [ ] Gotchi-only firmware build (strip official M5Stack apps: dance, AI agent, avatar, launcher, setup, etc.) — per GitHub feedback
- [ ] Handshake download via Web UI

### Priority 2: Enhancement
- [ ] Auto-upload scheduling (on HOME_NET connect)

### Priority 3: Advanced
- [ ] BLE spam functionality
- [ ] ESP-NOW device sync (PigSync)
- [ ] Evil portal mode

### Priority 4: Future
- [ ] RF module support (433MHz)
- [ ] pwngrid connection

## Known Issues
1. **SD Card permanently unavailable**: CoreS3 hardware pin conflict (SPI3 shared with LCD). No fix possible.
2. **Flash FATFS only**: Limited to ~2MB for all file storage
3. **WiFi/BLE coexistence**: Don't run BLE scan and WiFi promiscuous simultaneously without checking

## Code Health
- Firmware: ~3,500 lines total (OOP, well-organized)
- Server: GoFrame v2 (standard MVC pattern)
- App: Flutter with Riverpod state management
- Remote: ESP-NOW firmware (companion to main firmware)

## Evolution of Decisions
1. **Initial**: Monolithic gotchi.cpp with all logic in one file
2. **May 2026**: Split into mode/AI/XP/game/Achievement modules
3. **June 2026**: Full OOP refactoring - encapsulated manager classes, ModeInfo table, centralized behavior
4. **Current**: Stable OOP architecture, all features implemented, future enhancements pending
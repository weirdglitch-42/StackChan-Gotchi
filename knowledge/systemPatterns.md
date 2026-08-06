# System Patterns - StackChan-Gotchi

## Architecture Overview (Multi-Component)

```
┌─────────────────────────────────────────────────────────────┐
│              StackChan-Gotchi System                         │
│                                                              │
│  ┌──────────────┐  ┌──────────┐  ┌─────────┐  ┌──────────┐ │
│  │ Firmware      │  │ Server   │  │ App     │  │ Remote   │ │
│  │ (ESP-IDF)     │  │ (Go)     │  │ (Flutter)│  │ (C)      │ │
│  │ CoreS3 Robot  │◄─┤ REST/WS  │◄─┤ Mobile  │  │ ESP-NOW  │ │
│  └──────────────┘  └──────────┘  └─────────┘  └──────────┘ │
└─────────────────────────────────────────────────────────────┘
```

## Firmware Architecture (OOP - June 2026 Refactor)

```
App Layer (app_gotchi.cpp ~900 lines)
    │
    ▼
Core API Layer (gotchi.cpp ~350 lines)
    │
    ├──► ModeManager (mode_manager.cpp/h)
    │    └── Mode state machine, AP/netif management
    │
    ├──► WifiScanner (wifi_scanner.cpp/h)
    │    └── WiFi promiscuous mode, channel hopping 1-13
    │
    ├──► HandshakeParser (handshake_parser.cpp/h)
    │    └── EAPOL 4-way handshake detection
    │
    ├──► DeauthManager (deauth_manager.cpp/h)
    │    └── Deauth frame sending, attack task
    │
    ├──► BLEScanner (ble_scanner.cpp/h)
    │    └── BLE GAP scanning, device discovery
    │
    └──► NetworkDatabase (network_db.cpp/h)
         └── Network/handshake/BLE vectors + persistence
```

### Supporting Classes
| Class | File | Purpose |
|-------|------|---------|
| ModeInfo | mode.cpp/h | Static table: all mode properties centralized |
| XPSystem | xp_system.cpp/h | XP/level progression, 42 levels, prestige |
| AchievementSystem | achievement_system.cpp/h | 37 achievements, daily challenges |
| GpsManager | gps.cpp/h | GPS NMEA parsing (GGA, RMC) |
| WebManager | web_manager.cpp/h | CONFIG mode HTTP server at 192.168.4.1 |
| RogueManager | rogue_manager.cpp/h | ROGUE mode beacon spam, NVS persistence |

## Key Design Patterns

### 1. ModeInfo Table Pattern
All mode-specific behavior is centralized in a static table (`mode.cpp`):
```cpp
struct ModeInfo {
    const char* name;
    const char* mood;
    avatar::Emotion avatarEmotion;
    float xpMultiplier;
    int hopIntervalMs;
    bool enableDeauth;
    bool enableChannelHop;
    // ... visual/audio properties
};
```

### 2. RAII Resource Management
WiFi and BLE are managed with RAII patterns - init/deinit are explicit and paired:
- Always deinitialize current state BEFORE reinitializing new state
- WiFi must remain running; don't constantly start/stop

### 3. FreeRTOS Task Pattern
Long-running operations use dedicated FreeRTOS tasks:
- Scanning tasks (WiFi, BLE) run in their own tasks
- Deauth attacks run in a dedicated task
- Main loop runs in the app task

### 4. NVS + Flash FATFS Dual Storage
- **NVS**: Small key-value data (XP, level, achievements, config)
- **Flash FATFS**: Larger files (network JSON, handshake logs, wardrive CSVs)

### 5. Event-Driven Mode Switching
Mode transitions are event-driven:
```cpp
modeManager.setMode(Mode::HUNT);  // Triggers WiFi reinit, neon change, etc.
```

## Server Architecture (GoFrame v2)

```
main.go
  └── cmd/
       └── internal/
            ├── controller/   ← HTTP/WS request handlers
            ├── logic/        ← Business logic
            ├── dao/          ← Data access
            ├── model/        ← Data structures
            ├── service/      ← Service interfaces
            └── middleware/    ← Auth, logging, etc.
```

## App Architecture (Flutter)

```
lib/
├── main.dart            ← Entry point
├── app_state.dart       ← Global state (Riverpod)
├── model/               ← Data models
├── view/                ← UI screens/widgets
├── network/             ← API client
└── util/                ← Utilities
```

## Cross-Component Communication

```
┌─────────────┐   HTTP/WS   ┌──────────┐   REST/WS   ┌─────────┐
│  Firmware   │◄──────────►│  Server  │◄───────────►│  App    │
│  (AP:       │             │  (GoFrame)│             │ (Flutter)│
│   192.168.  │             │           │             │         │
│   4.1)      │             │           │             │         │
└─────────────┘             └──────────┘             └─────────┘
       │                                                    │
       │ ESP-NOW                                            │
       ▼                                                    │
┌──────────┐                                                │
│  Remote  │◄───────────────────────────────────────────────┘
└──────────┘
```

## Critical Implementation Paths
1. **Mode switch**: touch event → ModeManager.setMode() → WiFi/BLE reinit → UI update
2. **WiFi scan**: WifiScanner task → promiscuous callback → packet filter → NetworkDatabase
3. **Handshake capture**: WifiScanner → HandshakeParser → EAPOL state machine → +25 XP
4. **XP earn**: any source → XPSystem.addXp() → level check → NVS save → UI update
5. **CONFIG mode**: long-press → ModeManager → WiFi AP start → WebManager HTTP server
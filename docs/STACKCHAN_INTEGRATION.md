# StackChan-Gotchi: Robot Integration

How StackChan-Gotchi firmware interfaces with the StackChan robot hardware.

---

## Overview

StackChan-Gotchi reuses the StackChan HAL layer but replaces the xiaozhi-esp32 AI voice framework with a custom "Gotchi" pet-mode application. The robot's physical capabilities (face display, head movement, neon lights) are leveraged for gamification.

```
StackChan-Gotchi Architecture:
┌─────────────────────────────────────────┐
│       app_gotchi.cpp (~900 lines)        │
│  - Mode cycling, touch handling          │
│  - UI rendering, XP/achievement display │
├─────────────────────────────────────────┤
│       gotchi.cpp (~350 lines)           │
│  - Core API (OOP manager classes)       │
├─────────────────────────────────────────┤
│       HAL Layer (xiaozhi-esp32)          │
│  - Display, touch, servo, LEDs, audio    │
└─────────────────────────────────────────┘
```

---

## Robot Features Used

### Display (Face + UI)

StackChan-Gotchi uses the LCD display for:
- **Avatar**: Animated robot face with emotion expressions
- **Speech bubbles**: Mode name display, XP notifications
- **Stats overlay**: Networks, XP, level, GPS, heap
- **Status bar**: Mode indicator, battery (optional)

**Emotions per mode** (defined in `mode.cpp`):
| Mode | Avatar Emotion |
|------|---------------|
| IDLE | HAPPY |
| SCOUT | NEUTRAL |
| HUNT | ANGRY |
| WARDIVE | NEUTRAL |
| SPECTRUM | NEUTRAL |
| BLE-SCAN | NEUTRAL |
| ROGUE | ANGRY |
| CONFIG | HAPPY |
| STATS | NEUTRAL |
| HOME_NET | HAPPY |

### Head Movement

Head servo control is used for:
- **Idle animation**: Subtle movement when idle
- **Activity response**: Head moves faster with more networks
- **Mode transitions**: Head movement speed changes

**Implementation** (`app_gotchi.cpp`):
- Uses `Hal::setServoAngle()` for yaw/pitch
- Speed multiplier: `baseSpeed + (networkCount * 0.1)`
- Pauses on touch interaction

### Neon Lights (RGB LEDs)

12 RGB LEDs on robot body provide mode-specific visual indicators:

| Mode | RGB Color (R,G,B) |
|------|-------------------|
| IDLE | `{0x00, 0x80, 0x00}` Green |
| SCOUT | `{0x00, 0x00, 0xFF}` Blue |
| HUNT | `{0x00, 0xFF, 0x80}` Green-Cyan |
| WARDIVE | `{0xFF, 0x80, 0x00}` Orange |
| SPECTRUM | Rainbow cycle |
| BLE-SCAN | `{0x80, 0x00, 0xFF}` Blue-Purple |
| ROGUE | `{0xFF, 0x40, 0x00}` Orange |
| CONFIG | `{0x80, 0x00, 0x80}` Purple |
| STATS | `{0x80, 0x80, 0xFF}` Purple-White |
| HOME_NET | `{0x00, 0xFF, 0xFF}` Cyan |

**Brightness**: Configurable via web UI (1-100)

### Touch Interaction

- **Left/Right tap**: Cycle modes
- **Long press (top)**: Enter CONFIG mode
- **Touch pauses**: Robot head movement pauses on touch

**Head touch (Si12T)** is available but not actively used in Gotchi mode (reserved for future features).

---

## Hardware Interfaces

### Display Integration

```cpp
// Avatar emotion setting (via HAL)
hal->avatar.setEmotion(emotion);

// Speech bubble (via HAL)
hal->avatar.showSpeechBubble(text);

// Custom rendering (direct LVGL)
lv_obj_t* screen = lv_screen_active();
```

StackChan-Gotchi uses a custom LVGL screen (`gotchi_screen`) instead of the xiaozhi avatar system.

### Servo Integration

```cpp
// Head movement (via HAL)
hal->setServoAngle(1, yawAngle);   // Yaw servo (ID=1)
hal->setServoAngle(2, pitchAngle); // Pitch servo (ID=2)

// Servo power control
hal->setServoPowerEnabled(true/false);
```

**Silent Mode**: When `silentMode` config flag is set, servo torque is disabled on startup for quiet operation.

### LED Integration

```cpp
// Set all LEDs to mode color
hal->showRgbColor(r, g, b);

// Individual LED control
hal->setRgbColor(index, r, g, b);
hal->refreshRgb();

// Brightness control
hal->setBackLightBrightness(brightness);
```

---

## Robot Modes (vs Gotchi Modes)

StackChan-Gotchi replaces the default StackChan modes:

| StackChan Default | StackChan-Gotchi | Notes |
|-------------------|------------------|-------|
| AI Voice Assistant | IDLE | Idle with robot phrases |
| - | SCOUT | Passive WiFi scanning |
| - | HUNT | Active with deauth |
| - | WARDIVE | GPS wardriving |
| - | SPECTRUM | Channel analysis |
| - | BLE-SCAN | BLE device discovery |
| - | ROGUE | Beacon spam |
| App Config | CONFIG | Web config portal |
| - | STATS | Achievement display |
| - | HOME_NET | WiFi upload mode |

---

## Power Management

### Battery Monitoring

```cpp
uint8_t level = hal->getBatteryLevel();    // 0-100%
bool charging = hal->isBatteryCharging();  // Charging state
```

Battery level can be displayed in the UI (optional feature).

### Servo Power

```cpp
hal->setServoPowerEnabled(false);  // Disable servo torque
hal->setServoPowerEnabled(true);   // Enable servo torque
```

Used for silent mode and power saving.

---

## File System Integration

### Flash FATFS

Used for persistent storage (SD card unavailable):

| File | Purpose |
|------|---------|
| `/sdcard/networks.json` | Discovered WiFi networks |
| `/sdcard/handshakes/` | Captured EAPOL handshakes |
| `/sdcard/wardrive.csv` | WiGLE-format wardriving log |
| `/sdcard/config.json` | Gotchi configuration |

### NVS

Used for small persistent data:

| Key | Purpose |
|-----|---------|
| `xp` | Current XP |
| `level` | Current level (1-42) |
| `prestige` | Prestige count |
| `achievements` | Unlocked achievements JSON |
| `challenges` | Daily challenge progress |
| `stats` | Discovery stats |
| `config` | JSON config blob |

---

## Build Configuration

### Board Selection

```
CONFIG_BOARD_TYPE_M5STACK_STACK_CHAN=y
```

### ESP-IDF Components

Required components for StackChan-Gotchi:
- `esp_wifi` - WiFi scanning
- `esp_http_server` - CONFIG mode HTTP
- `nvs_flash` - NVS storage
- `wear_levelling` + `FATFS` - Flash filesystem
- `esp_timer` - Periodic timers
- `freertos` - Task management
- `nimBLE` - BLE scanning

### Memory Considerations

- **PSRAM preferred**: WiFi packet buffers, BLE data, network lists
- **Flash FATFS**: ~2MB max for all files
- **Stack size**: Allocate sufficient stack for WiFi/BLE tasks

---

## Key Differences from Stock StackChan

| Feature | Stock StackChan | StackChan-Gotchi |
|---------|-----------------|------------------|
| Framework | xiaozhi-esp32 AI | Custom Gotchi pet mode |
| Primary function | Voice assistant | Network reconnaissance |
| UI | Avatar + chat | Stats + gamification |
| Modes | AI interaction | 10 operational modes |
| WiFi | Station mode | Promiscuous + STA |
| BLE | GATT server | Scanner |
| Storage | App data | Network/handshake files |

---

## Integration Points

### Starting Gotchi Mode

```cpp
// In app_main() or after boot
Hal::init();
Gotchi::init();  // Custom initialization

// Or switch from xiaozhi to Gotchi
xiaozhi_cleanup();
gotchi_start();
```

### Exiting to Stock StackChan

```cpp
// Graceful shutdown
gotchi_stop();
xiaozhi_init();
```

This allows dual-firmware capability if needed.

---

## Reference Implementation

- **Main UI**: `firmware/main/apps/app_gotchi/`
- **Core API**: `firmware/main/gotchi/gotchi.cpp`
- **Mode definitions**: `firmware/main/gotchi/mode.cpp`
- **Avatar emotions**: `firmware/main/hal/board/stackchan_display.cc`
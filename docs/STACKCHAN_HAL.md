# StackChan HAL Architecture

Hardware Abstraction Layer design for the StackChan firmware.

---

## Architecture Overview

```
┌─────────────────────────────────────────────────────┐
│              Application Layer (Gotchi)             │
│  - app_gotchi.cpp (UI, mode handling)               │
│  - gotchi.cpp (core API)                            │
├─────────────────────────────────────────────────────┤
│              HAL Class (hal.h/hal.cpp)              │
│  - Public API for display, touch, servo, LEDs,      │
│    audio, BLE, network, IMU, power                 │
├─────────────────────────────────────────────────────┤
│              HAL Bridge (hal_bridge.*)              │
│  - Connects HAL to xiaozhi-esp32 core               │
├─────────────────────────────────────────────────────┤
│           M5StackCoreS3Board (stackchan.cc)        │
│  - Board-level initialization                      │
│  - AXP2101, AW9523, display, camera, touch         │
├─────────────────────────────────────────────────────┤
│              Device Drivers                         │
│  - Servo, display, camera, audio codecs,           │
│    touch, IMU, RTC, IO expander, BLE               │
├─────────────────────────────────────────────────────┤
│              ESP-IDF Drivers                        │
│  - i2c_master, spi, i2s, gpio, wifi, nimble        │
└─────────────────────────────────────────────────────┘
```

---

## HAL Class Public API

### System Functions

```cpp
delay(ms);                          // Blocking delay
millis();                           // Milliseconds since boot
feedTheDog();                       // Watchdog reset
getFactoryMac();                    // Factory MAC address
reboot();                           // Software reboot
getBatteryLevel();                  // Battery percentage (0-100)
isBatteryCharging();                // Charging state
IsExternalPowerConnected();        // USB power detect
IsDischarging();                    // Battery drain detect
factoryReset();                     // Clear NVS, reset device
```

### Display Functions

```cpp
lvTouchpad;                         // LVGL touch input device
bootLogo();                         // Show M5Stack boot logo
lvglLock();                         // Mutex lock for LVGL
lvglUnlock();                       // Mutex unlock for LVGL
setBackLightBrightness(level);      // Set 1-100
getBackLightBrightness();           // Get current level
```

### Servo Functions

```cpp
setServoAngle(servoId, angleDeg);  // Yaw: -128 to +128, Pitch: 0 to 90
getServoAngle(servoId);             // Get current angle
setServoPowerEnabled(enabled);       // Enable/disable servo power
```

### RGB LED Functions

```cpp
setRgbColor(index, r, g, b);        // Set individual LED (0-11)
showRgbColor(r, g, b);              // Show color on all 12 LEDs
refreshRgb();                       // Refresh LED state
```

### Touch Callbacks

```cpp
onHeadPetGesture;                   // Signal: Press, Release, SwipeForward, SwipeBackward
```

### BLE Functions

```cpp
startBleServer();                   // Start BLE GATT server
isBleConnected();                   // Check BLE connection
startAppConfigServer();             // Start app config service
isAppConfiged();                    // Check config status
// Callbacks: motionDataCb, avatarDataCb, configDataCb, rgbDataCb
```

### IMU Callbacks

```cpp
onImuMotionEvent;                   // Signal: Shake, PickUp
```

### WebSocket Functions

```cpp
startWebSocketAvatarService();      // Start WS avatar server
// Callbacks: motionCb, avatarCb, callCb, textCb, videoCb, danceCb
```

### RTC Functions

```cpp
syncRtcTimeToSystem();              // Sync RTC to system time
syncSystemTimeToRtc();              // Sync system to RTC
setTimezone(tz);                    // Set timezone string
getTimezone();                      // Get timezone string
```

### Audio Functions

```cpp
setSpeakerVolume(volume);          // Set 0-100
getSpeakerVolume();                 // Get current volume
startMicTest();                     // Start mic test mode
getMicWaveformFrame();              // Get mic waveform data
```

---

## Initialization Sequence

```cpp
Hal::init() {
    1. nvs_flash_init()              // NVS storage
    2. xiaozhi_board_init()          // AXP2101, AW9523, display, camera, touch
    3. xiaozhi_mcp_init()            // Register MCP tools for AI control
    4. head_touch_init()             // Start Si12T touch sensor task
    5. io_expander_init()            // Initialize PY32 IO expander
    6. rtc_init()                    // Initialize PCF8563 RTC
    7. imu_init()                    // Initialize BMI270 IMU task
    8. servo_init()                  // Initialize servo bus (UART1)
    9. lvgl_init()                   // Initialize LVGL and touch input
}
```

---

## Key HAL Components

### hal_servo.cpp

Controls head movement via FEETECH SCSCL protocol.

- **UART**: UART_NUM_1, 1,000,000 baud, 8N1
- **Servo IDs**: 1 (Yaw), 2 (Pitch)
- **Position mapping**: `raw = zero_pos + angle * 16 / 5 / 10`
- **Angle limits**: Yaw -128° to +128°, Pitch 0° to 90°
- **Servo power**: Controlled via IO Expander pin 0

### hal_io_expander.cpp

Controls PY32 IO Expander (AW9523) for RGB LEDs and servo power.

- **I2C Address**: 0x58
- **Pin 0**: Servo power enable (VM EN)
- **Pin 13**: RGB LED data output
- **Boot delay**: ~1200ms during init

### hal_head_touch.cpp

Detects head touch gestures via Si12T sensor.

- **I2C Address**: 0x68
- **Channels**: 3-zone capacitive touch
- **Gestures**: Press, Release, SwipeForward, SwipeBackward
- **Swipe threshold**: 40% of total width
- **Polling interval**: 50ms
- **Sensitivity**: Level 3

### hal_imu.cpp

Motion detection via BMI270 6-axis IMU.

- **I2C Address**: 0x69
- **Motion events**: Shake, PickUp
- **Task**: Polls IMU at configured interval

### hal_rtc.cpp

Time synchronization via PCF8563 RTC.

- **Features**: RTC ↔ system time sync, timezone support
- **Auto-sync**: On boot, after time set

### hal_ble.cpp

BLE GATT server for app configuration.

- **Services**: Motion data, avatar data, config data, RGB control, battery
- **App config**: WiFi provisioning, device settings

### hal_ws_avatar.cpp

WebSocket avatar service for remote control.

- **Binary protocol**: Audio (0x01), video (0x02), avatar control (0x03), motion (0x04)
- **Signals**: Call, text, video, dance sequences

### hal_mcp.cpp

MCP (Model Context Protocol) tools for AI control.

| Tool | Function |
|------|----------|
| `get_head_angles` | Get current yaw/pitch |
| `set_head_angles` | Set head position |
| `set_led_color` | Set LED RGB values |
| `create_reminder` | Create timed reminder |
| `get_reminders` | List active reminders |
| `stop_reminder` | Stop reminder by ID |

---

## Board Initialization (stackchan.cc)

`M5StackCoreS3Board::init()` performs:

1. **PMU init**: AXP2101 configuration (charge current, DLDO1 for backlight)
2. **IO Expander init**: AW9523 init with ~1200ms boot delay
3. **Display init**: ILI9342 SPI at 40MHz, LVGL integration
4. **Touch init**: FT6336 I2C at 0x38, 50Hz polling
5. **Camera init**: DVP interface configuration (optional)
6. **Audio init**: ES7210 + AW88298 codec configuration
7. **I2S init**: Audio path setup at 24kHz

---

## Pin Configuration

Defined in `board/config.h`:

```cpp
// Servo UART1
#define SERVO_UART_TX_PIN    6
#define SERVO_UART_RX_PIN    7

// GPS UART2
#define GPS_UART_TX_PIN      17
#define GPS_UART_RX_PIN      18

// RGB/LED
#define RGB_DATA_PIN         13    // via IO Expander
#define WS2812_PIN           21    // CoreS3 internal LEDs

// Display SPI
#define LCD_MOSI_PIN         37
#define LCD_MISO_PIN         35
#define LCD_SCLK_PIN         36
#define LCD_CS_PIN           3
#define LCD_DC_PIN           35

// Audio I2S
#define I2S_MCLK_PIN         0
#define I2S_WS_PIN           33
#define I2S_BCLK_PIN         34
#define I2S_DIN_PIN          14
#define I2S_DOUT_PIN         13

// Codec I2C
#define CODEC_I2C_SDA        12
#define CODEC_I2C_SCL        11

// Camera DVP
#define CAM_DATA_PINS        {39, 40, 41, 42, 15, 16, 48, 47}
#define CAM_VSYNC_PIN        46
#define CAM_HREF_PIN         38
#define CAM_PCLK_PIN         45

// Touch
#define TOUCH_DISPLAY_ADDR   0x38  // FT6336
#define TOUCH_HEAD_ADDR      0x68  // Si12T
```

---

## BLE GATT Services

| Service UUID | Characteristic | Description |
|--------------|----------------|-------------|
| Motion | Motion data | Head position, movement commands |
| Avatar | Avatar data | Face expression, speech |
| Config | Config data | WiFi, device settings |
| RGB | RGB control | LED color commands |
| Battery | Battery level | Read-only |

---

## WebSocket Binary Protocol

| Opcode | Message Type | Description |
|--------|-------------|-------------|
| 0x01 | Opus Audio | Encoded audio data |
| 0x02 | JPEG Video | Video frame data |
| 0x03 | Avatar Control | Face expression commands |
| 0x04 | Motion Control | Head position commands |
| 0x05 | Camera Start | Start camera stream |
| 0x06 | Camera Stop | Stop camera stream |
| 0x07 | Text Message | Display text on avatar |
| 0x09-0x0C | Call Signaling | VoIP call control |
| 0x10/0x11 | Heartbeat | Keep-alive packets |
| 0x12/0x13 | Video Mode | Toggle video mode |
| 0x14 | Dance | Trigger dance sequence |
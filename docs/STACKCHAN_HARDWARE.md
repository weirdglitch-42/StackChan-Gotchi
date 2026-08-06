# StackChan Hardware Reference

Complete hardware specifications for the M5Stack StackChan robot (CoreS3 variant).

---

## Overview

**Model**: M5Stack StackChan with CoreS3 main unit
**Framework**: ESP-IDF v5.5.4 (xiaozhi-esp32 based)
**Repository**: [M5Stack/M5Stack-StackChan](https://github.com/M5Stack/M5Stack-StackChan)

The StackChan is an animated robot companion with movable head, expressive LCD face, touch interaction, and audio capabilities. StackChan-Gotchi extends this platform with WiFi/BLE reconnaissance features.

---

## MCU Specifications

| Parameter | Value |
|-----------|-------|
| **Model** | ESP32-S3 (Xtensa LX7 dual-core) |
| **CPU Frequency** | 240MHz |
| **Flash** | 16MB (SPI, QSPI) |
| **PSRAM** | 8MB (Octal SPI) |
| **WiFi** | 802.11 b/g/n, 2.4GHz |
| **Bluetooth** | BLE 5.0 (NimBLE stack) |
| **GPIO Pins** | 40+ available |

---

## Robot Body Components

### Servos (Head Movement)

Two FEETECH SCSCL serial bus servos control head articulation:

| Servo | ID | UART | GPIO | Baudrate | Default Zero | Raw Range | Angle Limit |
|-------|----|------|------|----------|--------------|-----------|-------------|
| **Yaw** (horizontal) | 1 | UART1 | TX=6, RX=7 | 1,000,000 | 460 | 0-1000 | -128° to +128° |
| **Pitch** (vertical) | 2 | UART1 | TX=6, RX=7 | 1,000,000 | 620 | 0-1000 | +3° to +87° |

- **Protocol**: SCSCL (half-duplex serial)
- **Position conversion**: 1 raw step = 0.3125 degrees
- **Servo power**: Controlled via IO Expander pin 0 (VM EN)

**Source**: `firmware/main/hal/hal_servo.cpp`

### RGB LEDs

| Location | Count | Controller | Control Method |
|----------|-------|------------|----------------|
| **Robot body ring** | 12x RGB | PY32 IO Expander (AW9523) | I2C, pin 13 |
| **CoreS3 main unit** | 2x WS2812B | ESP32-S3 | GPIO 21 direct |

IO Expander I2C address: `0x58`

**Source**: `firmware/main/hal/hal_io_expander.cpp`

### Battery & Power

| Parameter | Value |
|-----------|-------|
| **Battery** | 550mAh Li-Po |
| **PMU** | AXP2101 (I2C: 0x34) |
| **Charge current** | 700mA (configurable 0-1000mA) |
| **Backlight control** | AXP2101 DLDO1 |
| **Idle shutdown** | 600 seconds (configurable) |
| **Power save timer** | 300s inactivity |

---

## I2C Devices

| Device | Address | Interface | Purpose |
|--------|---------|-----------|---------|
| **PMU (AXP2101)** | 0x34 | I2C | Power management, battery charging |
| **IO Expander (AW9523)** | 0x58 | I2C | RGB LEDs, servo power |
| **Display Touch (FT6336)** | 0x38 | I2C | Capacitive touch panel (50Hz) |
| **Head Touch (Si12T)** | 0x68 | I2C | 3-channel touch sensor, gesture detection |
| **IMU (BMI270)** | 0x69 | I2C | 6-axis accelerometer/gyroscope |
| **Speaker Amp (AW88298)** | Default | I2C | Audio output |
| **Mic ADC (ES7210)** | Default | I2C | Audio input (3 channels) |
| **RTC (PCF8563)** | - | I2C | Real-time clock |

### Head Touch Gestures (Si12T)

- **Press**: Single tap on head
- **Release**: Lift finger from head
- **SwipeForward**: Slide from back to front (>40% width)
- **SwipeBackward**: Slide from front to back (>40% width)
- **Sensitivity level**: 3
- **Polling interval**: 50ms

---

## Display System

| Parameter | Value |
|-----------|-------|
| **Size** | 2.0" TFT LCD |
| **Resolution** | 320 x 240 pixels |
| **Color depth** | 262K colors (RGB565, 16-bit) |
| **Controller** | ILI9341-compatible |
| **Interface** | SPI (40MHz) |
| **Color order** | BGR |
| **Backlight** | AXP2101 DLDO1 (range 20-28 from 1-100 brightness) |
| **Framework** | LVGL v9.4.0 |

### Display Touch (FT6336)

- **Type**: Capacitive single-point touch
- **I2C Address**: 0x38
- **Polling rate**: 20ms (50Hz)
- **Data format**: 6-byte packet (touch count, X, Y)

---

## Audio System

### I2S Interface

| Signal | GPIO | Function |
|--------|------|----------|
| **MCLK** | GPIO 0 | Master clock |
| **WS (LRCLK)** | GPIO 33 | Word select |
| **BCLK** | GPIO 34 | Bit clock |
| **DIN** | GPIO 14 | Microphone input |
| **DOUT** | GPIO 13 | Speaker output |

### Codec Configuration

| Codec | Channels | Sample Rate | Purpose |
|-------|----------|-------------|---------|
| **ES7210** | 3 (MIC1, MIC2, MIC3) | 24kHz | Microphone ADC |
| **AW88298** | Mono/Stereo | 24kHz | Speaker amplifier |

---

## Camera System (DVP Interface)

| Signal | GPIO | Function |
|--------|------|----------|
| **D0-D3** | GPIO 39-42 | Data bits 0-3 |
| **D4-D5** | GPIO 15-16 | Data bits 4-5 |
| **D6-D7** | GPIO 48-47 | Data bits 6-7 |
| **VSYNC** | GPIO 46 | Vertical sync |
| **HREF** | GPIO 38 | Horizontal reference |
| **PCLK** | GPIO 45 | Pixel clock |
| **XCLK** | 20MHz external crystal | Camera clock |

**Supported formats**: YUV422P (YUYV), RGB565, RGB24, YUV420, JPEG

---

## GPS Module (Optional)

| Parameter | Value |
|-----------|-------|
| **Connection** | UART2 (PORT.C) |
| **TX GPIO** | GPIO 17 |
| **RX GPIO** | GPIO 18 |
| **Baudrate** | 115200 |
| **Protocol** | NMEA (GGA, RMC sentences) |

Compatible with GPS-BDS Unit v1.1.

---

## GPIO Pin Summary

```
Servo UART1:      TX=GPIO6,  RX=GPIO7,  baud=1,000,000
GPS UART2:        TX=GPIO17, RX=GPIO18,  baud=115,200
RGB LEDs:         Pin 13 via IO Expander (I2C)
Main LEDs:        GPIO 21 (WS2812B x2)
Display SPI:      MOSI=GPIO37, MISO=GPIO35, SCLK=GPIO36, CS=GPIO3, DC=GPIO35
Audio I2S:        MCLK=GPIO0, WS=GPIO33, BCLK=GPIO34, DIN=GPIO14, DOUT=GPIO13
Codec I2C:        SDA=GPIO12, SCL=GPIO11
Touch:            FT6336 @ 0x38 (display), Si12T @ 0x68 (head)
Camera DVP:       D0-7=GPIO39-42,15,16,48,47; VSYNC=GPIO46, HREF=GPIO38, PCLK=GPIO45
Boot:             GPIO0
```

---

## Storage

| Type | Size | Notes |
|------|------|-------|
| **NVS** | Key-value | XP, level, achievements, config |
| **Flash FATFS** | ~2MB | Networks, handshakes, wardrive CSVs |
| **SD Card** | **UNAVAILABLE** | Hardware pin conflict (SPI3 shared with LCD) |

**SD Card Issue**: CoreS3 LCD (SPI3) and microSD share pins 35/36/37. This is a hardware limitation with no workaround. All file storage uses Flash FATFS.

---

## Hardware Constraints

1. **Single WiFi radio**: ESP32-S3 has one WiFi radio — modes that need STA must stop AP first
2. **SD card unavailable**: All persistent files use Flash FATFS (~2MB limit)
3. **PSRAM preferred**: Use PSRAM for large buffers (WiFi packets, BLE data, network lists)
4. **IO Expander boot time**: ~1200ms delay during initialization
5. **Servo power**: Must be enabled via IO Expander pin 0 before servo operation
6. **WiFi/BLE coexistence**: Don't run BLE scan and WiFi promiscuous simultaneously without checking

---

## Reference Files

| File | Content |
|------|---------|
| `hal/hal_servo.cpp` | SCSCL protocol, servo positioning |
| `hal/hal_io_expander.cpp` | AW9523 IO expander, RGB control |
| `hal/hal_head_touch.cpp` | Si12T gesture detection |
| `hal/hal_imu.cpp` | BMI270 motion detection |
| `hal/hal_rtc.cpp` | PCF8563 time sync |
| `hal/hal.cpp` | HAL initialization |
| `board/stackchan.cc` | Board-level init, AXP2101, display |
| `board/config.h` | Pin definitions |
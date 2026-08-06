# third_party - vendored xiaozhi-esp32 sources

These files are copied from [xiaozhi-esp32](https://github.com/78/xiaozhi-esp32)
(v2.2.4, as vendored in the M5Stack StackChan firmware v1.4.1) and are needed
by the standalone HAL:

| File | Used by |
|------|---------|
| settings.h/.cc          | hal_servo.cpp (servo zero-pos NVS), hal_rtc.cpp (timezone) |
| xiaozhi_board/axp2101.* | board.cc (PMIC battery/charging) |
| xiaozhi_board/i2c_device.* | board.cc (I2C register helpers) |
| xiaozhi_board/backlight.*  | board.cc (brightness ramp) |

They are unmodified upstream code. Keep the upstream license headers intact.
If you pull a newer xiaozhi-esp32, re-copy these files rather than patching.

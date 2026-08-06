# Active Context - StackChan-Gotchi

## Current Focus
- Firmware enhancements: HOME_NET mode, WiGLE upload, handshake parser rewrite, silent mode, config expansion
- All major features are implemented; remaining items are future enhancements

## Recent Events (Sliding Window - Max 10)

### 2026-08-06: Repo Consolidation - Standalone Firmware Now Lives Here
- This repo (StackChan-Gotchi) is now the canonical home of the standalone gotchi firmware. History was rewritten (orphan branch): the tree is the extracted gotchi firmware, the monorepo-era tree (Go server, Flutter app, ESP-NOW remote, gotchi-in-monorepo) is preserved on the `monorepo` branch (tip daac836).
- Earlier 2026-08-06 events below reference `/mnt/1tb-ssd/git/gotchi-firmware` - that directory was the staging repo for the extraction and is now redundant; all of it is in this repo. Upstream clone remains at `/mnt/1tb-ssd/git/StackChan` (M5Stack main).

### 2026-08-06: Head Movement Fix - Velocity Clamp (b58b732)
- Audited the full head-motion path (app updateHeadAnimation → mode patterns → Motion → Servo spring → ScsServo writes):
  - **Fast turning root cause**: gotchi re-issues head targets every 200-500ms (ROGUE 200ms), faster than the spring settles (~470ms) → animation commands up to ~200°/s, servo chases at max.
  - **Limit-hitting root cause**: upstream Y-axis stall protection false-triggers during rapid retargets (position-stuck + current-spike matches normal acceleration lag) → shrinks the runtime raw limit → head presses into it.
  - Fixes: rate clamp in `Servo::update()` (max 20 angle units/20ms tick ≈ 100°/s, `_max_angle_delta_per_tick` tunable), stall protection disabled on pitch (`enableStallProtection=false`, invalid-read guard stays), ROGUE sweep 200→400ms.
- Verified build + flash + clean boot. Physical smoothness needs eyeballing on device.

### 2026-08-06: Upstream Sync - Servo Protection (gotchi-firmware 251aa90)
- Pulled v1.4.2-era upstream fixes into the standalone repo from `/mnt/1tb-ssd/git/StackChan` (M5Stack main, fork point da156e1):
  - **Invalid servo position read guard** (65193e8): SCS bus returns -1 on failed feedback → previously wild head angles; now falls back to internal angle. CONFIRMED ACTIVE on device (warn logs "ignore invalid current pos: -1").
  - **Y-axis stall protection** (893ee38): current/load monitoring via servo feedback, runtime limits back off + motion stops when head is physically blocked (enabled on pitch servo).
  - motion_math extraction (0243584) + `stop_motion_at_angle` helper + `sdkconfig.defaults.local` overlay (5bda3e4).
- Skipped (dropped subsystems in standalone): BLE GATT fragmentation, server-URL Kconfig, secret_logic routing, AI-agent autostart, display touch-debounce (AI-agent SetupUI), version bump.
- Old repo still has the same servo bugs if ever rebuilt — same pulls apply to `firmware/main/hal/hal_servo.cpp` + `stackchan/motion/`.

### 2026-08-06: Standalone Firmware Migration (gotchi-firmware)
- Extracted the gotchi app into a NEW standalone repo: `/mnt/1tb-ssd/git/gotchi-firmware` (git: weirdglitch-42 local, committed 1a8e7f8)
- New project = gotchi core + app_gotchi + slimmed HAL (board/display/touch/servos/RTC/RGB/battery) + stackchan avatar. Dropped: xiaozhi AI stack, launcher, camera, audio, BLE-HAL, OTA, other apps.
- Built & flashed to device with ESP-IDF v5.5.4 on Linux. 1.66MB binary (was ~5MB). All modes/XP/achievements working; old NVS data (XP=1600, Level 6) survived.
- **Bug found & fixed (was in this repo too): FATFS LFN disabled** (`CONFIG_FATFS_LFN_NONE`) — 4-char extensions like `config.json`/`networks.json` are rejected with EINVAL by 8.3-only FATFS. Config save NEVER persisted on flash in the old firmware either (loadConfig logs "not found" for any fopen failure, hiding it). Fix: `CONFIG_FATFS_LFN_HEAP=y` in the new repo's sdkconfig.defaults.
- **Bug found & fixed (compile error):** `achievement_system.cpp:71` used `AchievementSystem::DailyChallengeDef` (invalid qualified name — DailyChallengeDef is namespace-scope). This file was never recompiled in this repo (build object Jun 11 00:45 predates source 00:51 — the daily-challenge parser fix was never built/flashed). If rebuilding this repo, apply the same one-line fix (`AchievementSystem::DailyChallengeDef` → `DailyChallengeDef`).
- Gotchi app UX note: in standalone there is no launcher — swiping home (home indicator) closes the app to a blank screen; reboot to return. Reopen-on-close is a candidate fix.
- Old repo housekeeping: `nul` file at repo root is a Windows artifact (safe to delete).

### 2026-06-11: Code Review & Cleanup
- Full review of Gotchi firmware (~3,500 lines across 26 files)
- Fixed: logging format bug (`{}` → `%s %d`), random seeding (`esp_random()`), BLE GATT server conflict, HTTP server stack (4KB→8KB), WiGLE upload buffer (heap→PSRAM)
- Removed dead WiFi `startScan()`/`stopScan()` methods (blocking, never called — all modes use passive sniff)
- Added: handshake count NVS persistence, BLE scan duration config, network list pagination (10→20 networks + `networksTotal`)
- Fixed daily challenge parser (pipe-delimited strings → proper struct array)
- Created `docs/STACKCHAN_HARDWARE.md`, `docs/STACKCHAN_HAL.md`, `docs/STACKCHAN_INTEGRATION.md`
- Cleaned up `memory-bank/` → merged into `docs/`, archived `WARDIVE_PLAN.md`

### 2026-05-22: Major Firmware Update - HOME_NET, Uploads, Parser Rewrite
- **HOME_NET Mode**: New 10th operational mode for data upload over home WiFi (STA mode with EventGroup-based WiFi connection tracking)
- **WiGLE Upload**: Implemented from stub: HTTP POST with Basic auth (base64 API key), proper WiGLE CSV format (MAC,SSID,AuthMode,FirstSeen,Channel,RSSI,CurrentLatitude,CurrentLongitude,AltitudeMeters,AccuracyMeters,Type)
- **WPA-Sec Upload**: Handshake file upload to WPA-Sec implemented
- **Handshake Parser Rewrite**: Complete rewrite to 802.11-2020 spec for EAPOL-Key frame parsing; proper 4-way handshake message identification (M1-M4) with ANonce/SNonce/MIC extraction
- **Silent Mode**: Config flag disables servo torque on startup for quiet operation
- **Config Web UI Expansion**: WiGLE/WPA-Sec API keys, home SSID/password, neon brightness slider, head speed selector
- **WARDIVE Auto-Save**: Networks with valid GPS auto-saved to wardrive.csv every 30s with BSSID deduplication
- **XP Timing Fix**: Changed from modulo-based to elapsed-time tracking to prevent XP loss during lag
- **BLE Improvements**: Device names now stored in database; limit warning when max reached
- **GPS Fixes**: Baud rate 9600→115200; pins corrected to GPIO 17/18
- **Bug Fixes**: WiFi deinit added in mode transitions (HUNT, ROGUE, CONFIG stop); config task self-delete pattern fixed; unused variable warnings resolved

### 2026-05-19 (later): Hardware Verification & Correction
- Cross-referenced firmware source code (`hal_servo.cpp`, `hal_io_expander.cpp`) and official M5Stack StackChan docs
- **Fixed servo specs**: 2x SCS feedback servos on UART1 (GPIO 6/7), SCSCL protocol at 1MHz baud (was incorrectly documented as PWM on PB1/PB2)
- **Fixed LED specs**: Robot body has 12x RGB LEDs via PY32 IO Expander on I2C pin 13 (was incorrectly documented as 2x WS2812B on GPIO 21). CoreS3 main unit has separate 2x WS2812B on GPIO 21
- **Added missing peripherals**: AXP2101 PMIC, BM8563 RTC, 6-axis IMU, GC0308 camera, 550mAh battery, IR, NFC, dual MEMS mics, I2S amp
- Updated `hardware-constraints.md`, `techContext.md`, and `changelog.md` with verified information

### 2026-05-19: Initialized Memory Bank
- Created full memory-bank/ directory with all 7 core files
- Customized .clinerules with project-specific context:
  - Added `project-conventions.md` (coding standards, OOP architecture, component conventions)
  - Added `hardware-constraints.md` (CoreS3 pin conflict, memory, WiFi/BLE limits)
  - Updated `sequential-thinking.md` with StackChan-Gotchi specific Section 7
  - Updated `temporal-memory-bank.md` with project file pointers

### 2026-06: OOP Refactoring Completed
- Refactored monolithic gotchi.cpp (~1875 lines) into manager classes (~350 lines core)
- Created: ModeManager, WifiScanner, HandshakeParser, DeauthManager, BLEScanner, NetworkDatabase
- Code reduction: ~990 lines saved
- All 9 modes functioning correctly

### 2026-05: Feature Completion
- XP system expanded to 42 levels with secret levels (Marvin, Deep Thought)
- Achievement system: 37 achievements with XP rewards
- Daily challenges with streak tracking
- Enhanced STATS page with discovery/progress/system sections
- Web API `/api/stats` with full JSON stats

## Active Decisions
- ESP-IDF v5.5.4 is the locked framework version
- Mooncake framework for app lifecycle management
- OOP architecture is now the standard pattern
- All new features must use manager class pattern
- NVS for small data, Flash FATFS for files
- SD card code retained but handles unavailability gracefully

## Next Steps / Pending
- [ ] Handshake download via Web UI
- [ ] BLE spam functionality
- [ ] ESP-NOW device sync (PigSync)
- [ ] Evil portal mode
- [ ] RF module support (433MHz)

## Important Patterns & Learnings
- **WiFi must stay running**: Don't repeatedly init/deinit; deinit before reinit for mode transitions
- **SD card is permanently unavailable**: Don't waste time investigating workarounds
- **Use ESP-IDF directly**: Not Arduino WiFi wrappers
- **ModeInfo table**: Centralizing mode behavior eliminates switch statements
- **Manager class pattern**: Each scanning domain gets its own encapsulated class
- **PSRAM preferred**: For large buffers (WiFi packets, BLE data, network lists)
- **Windows CMD only**: Build scripts must be `.bat` not PowerShell

## Cross-Component Dependencies
- Firmware CONFIG mode → creates AP "StackChan-Config" at 192.168.4.1
- Firmware `/api/stats` → JSON endpoint consumed by server/app
- Go server → communicates with firmware via HTTP/WebSocket
- Flutter app → connects to Go server for remote management
- Remote → uses ESP-NOW for low-latency device control
# WARDIVE + HOME_NET + Upload Implementation Plan

## Status: Phase 1-4 Complete, Phase 5 Pending (2026-05-21)

### Overview
Comprehensive plan to implement wardriving data collection, WiGLE/WPA-Sec uploads, and home network connectivity for StackChan-Gotchi.

---

## Phase 1: WARDIVE CSV Auto-Saving ✅ COMPLETE

### Goal
Every new network discovered during WARDIVE mode gets saved to Flash FATFS with GPS coordinates in WiGLE-compatible CSV format.

### Files Changed
| File | Change |
|------|--------|
| `gotchi.h` | Add `authMode` (uint8_t) field to `NetworkInfo` struct |
| `gotchi.cpp` | Add WARDIVE CSV append logic in `update()`: deduplicate BSSIDs, save new networks with GPS coords |
| `storage.cpp` | Fix CSV format to WiGLE-compatible: `MAC,SSID,AuthMode,FirstSeen,Channel,RSSI,CurrentLatitude,CurrentLongitude,AltitudeMeters,AccuracyMeters,Type` |
| `storage.h` | Declare `getWardriveCSVPath()` Helper to resolve `/sdcard/wardrive.csv` path |

### Implementation Details
- Deduplication: Track BSSIDs already saved this session using `std::set<uint64_t>` (BSSID as uint64)
- AuthMode: 1=OPEN, 2=WPA, 3=WPA2, inferred from beacon frame capability info (default: WPA2)
- CSV written via `appendToWardriveCSV()` every ~30 seconds when in WARDIVE mode + GPS fix valid
- Uses Flash FATFS that already handles SD card unavailability gracefully

### WiGLE CSV Format
```
MAC,SSID,AuthMode,FirstSeen,Channel,RSSI,CurrentLatitude,CurrentLongitude,AltitudeMeters,AccuracyMeters,Type
```

---

## Phase 2: HOME_NET Mode (10th Operational Mode) ✅ COMPLETE

### Goal
A dedicated mode where the device stops scanning, connects to a known WiFi AP, then uploads collected data.

### Files Changed
| File | Change |
|------|--------|
| `gotchi.h` | Add `HOME_NET` to `Mode` enum. Add home network fields to `GotchiConfig`: `homeSSID[33]`, `homePassword[65]`. Add API: `startWardiveUpload()`, `getHomeSSID()`, `getHomePassword()`, `setHomeNetwork()` |
| `mode.cpp` | Add HOME_NET entry to MODE_TABLE: cyan neon `{0x00,0xFF,0xFF}`, no scanning, mood=HAPPY, xpMultiplier=0, not auto-rotating |
| `mode_manager.cpp` | `startMode(HOME_NET)`: stop scanning, deinit WiFi promiscuous, reinit as STA, connect to saved SSID. `stopMode(HOME_NET)`: disconnect, reinit WiFi for next mode |
| `storage.cpp/h` | Add `loadConfig`/`saveConfig` support for homeSSID/homePassword fields |

### Implementation Details
- ESP32-S3 has ONE WiFi radio → HOME_NET must fully stop scanning before connecting
- Connection sequence: `esp_wifi_stop()` → `esp_wifi_deinit()` → `esp_wifi_init()` → `esp_wifi_set_mode(WIFI_MODE_STA)` → `esp_wifi_set_config()` → `esp_wifi_start()` → `esp_wifi_connect()`
- Uses `esp_netif_create_default_wifi_sta()` for STA netif
- Connection timeout: 30 seconds (fail gracefully with UI message)
- Config saved to `/sdcard/config.json` on Flash FATFS

---

## Phase 3: WiGLE HTTP Upload ✅ COMPLETE

### Goal
Upload wardrive.csv to WiGLE when connected to home network.

### Files Changed
| File | Change |
|------|--------|
| `storage.cpp` | Replace `uploadToWigle()` stub with real HTTP implementation |
| `gotchi.cpp` | Add `startWardriveUpload()` that triggers WiGLE + WPA-Sec uploads |

### Implementation Details
- Endpoint: `POST https://api.wigle.net/api/v2/file/upload`
- Auth: `Authorization: Basic base64(APIKEY:)` (note trailing colon, no username needed for file upload)
- Content-Type: `multipart/form-data` with file field
- Uses `esp_http_client` (already linked in firmware)
- Upload progress tracked via callback, reported to UI
- Result codes: 200=success, 401=auth failed, 429=rate limited

---

## Phase 4: WPA-Sec Upload ✅ COMPLETE

### Goal
Upload handshake files to WPA-Sec for cracking.

### Files Changed
| File | Change |
|------|--------|
| `storage.cpp` | Replace `uploadToWpasec()` stub with HTTP POST |
| `gotchi.cpp` | Call from `startWardriveUpload()` after WiGLE upload |

### Implementation Details
- Placeholder: Upload `.hccapx` files to WPA-Sec API
- Only uploads if `wpasecKey` is configured
- Reports per-file upload status

---

## Phase 5: HOME_NET UI

### Goal
Show connection/upload progress on the StackChan display during HOME_NET mode.

### Files Changed
| File | Change |
|------|--------|
| `app_gotchi.cpp` | Add HOME_NET mode case in `renderUI()`: show connection status, upload progress, results |

### Implementation Details
- Display states:
  1. "Connecting to <ssid>..." (cyan text, spinning icon)
  2. "Connected! Uploading..." 
  3. "WiGLE: Uploading N networks..." (progress count)
  4. "WiGLE: ✓ Success!" or "WiGLE: ✗ Failed (reason)"
  5. "WPA-Sec: Uploading handshakes..."
  6. "All uploads complete! Tap to exit"
- Neon: Cyan pulse `{0x00, 0xFF, 0xFF}` / `{0x00, 0x88, 0x88}`

---

## Constraint Notes

- **SD card permanently unavailable** due to CoreS3 SPI3 pin conflict (LCD shares SPI3 pins)
- All writes use Flash FATFS (`/sdcard` mounted from internal flash via `esp_vfs_fat_spiflash_mount_rw_wl`)
- ESP32-S3 single WiFi radio → HOME_NET must fully stop scanning before connecting
- Uploads use `esp_http_client` with PSRAM buffers for request/response data
- WiFi must stay running per project conventions (mode transitions: deinit → reinit)

## Reference Projects

- **Pwnagotchi**: Wardrive CSV → WiGLE upload when internet available (BT tether, USB, home WiFi)
- **M5PORKCHOP**: Similar offline collection → upload pattern for ESP32
- **Wardriver Pwnagotchi Plugin**: Saves ALL networks (not just handshakes), WiGLE upload on connectivity

---

## Execution Order
1. ✅ Phase 1 — WARDIVE CSV auto-saving (core feature, quick win) — COMPLETE
2. ⏩ Phase 2 — HOME_NET mode scaffolding (prerequisite for uploads) — IN PROGRESS
3. ⬜ Phase 3 — WiGLE HTTP upload (main upload target)
4. ⬜ Phase 4 — WPA-Sec upload (secondary)
5. ⬜ Phase 5 — HOME_NET UI polish (user feedback)

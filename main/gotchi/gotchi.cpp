/*
 * SPDX-FileCopyrightText: 2026 StackChan-Gotchi
 * SPDX-License-Identifier: MIT
 */
#include "gotchi.h"
#include "storage.h"
#include "gps.h"
#include "xp_system.h"
#include "achievement_system.h"
#include "mode.h"
#include "network_db.h"
#include "handshake_parser.h"
#include "wifi_scanner.h"
#include "deauth_manager.h"
#include "ble_scanner.h"
#include "mode_manager.h"
#include <esp_log.h>
#include <nvs_flash.h>
#include <hal/hal.h>
#include <algorithm>
#include <esp_heap_caps.h>
#include <string.h>
#include <set>

static const char* TAG = "gotchi";

namespace gotchi {

static bool _initialized = false;
static uint32_t _startTime = 0;
static uint32_t _handshakesCaptured = 0;
static uint32_t _sessionStartTime = 0;
static uint32_t _sessionStartXP = 0;
static int32_t _minHeapSession = 0;
static bool _huntDisclaimerShown = false;
static uint16_t _lastTrackedChannels = 0;
static int _lastTrackedBLECount = 0;
static uint32_t _lastNetworkSaveTime = 0;
static uint32_t _lastUptimeMinute = 0;
static uint32_t _lastNetworkXpTime = 0;
static uint32_t _lastWardiveCSVSave = 0;
static std::set<uint64_t> _savedBSSIDs;  // Deduplication for wardrive CSV

static GotchiConfig _config;

const char* getModeName(Mode mode) {
    return getModeInfo(mode).name;
}

const char* getLevelTitle(int level) {
    if (level < 1 || level > 42) level = 1;
    return getXPSystem().getLevelTitle();
}

const char* getCurrentLevelTitle() {
    return getXPSystem().getLevelTitle();
}

int getXPForLevel(int level) {
    return getXPSystem().getXPForLevel(level);
}

int getXPToNextLevel() {
    return getXPSystem().getXPToNextLevel();
}

int getXPToMaxLevel() {
    return getXPSystem().getXPToMaxLevel();
}

int getXPProgress(int32_t xp, int level) {
    return getXPSystem().getXPProgress();
}

bool isLevelSecret(int level) {
    return getXPSystem().isLevelSecret(level);
}

bool isLevelUnlocked(int level) {
    return getXPSystem().isLevelUnlocked(level);
}

float getXPMultiplier() {
    return getXPSystem().getXPMultiplier();
}

static void saveToNVS() {
    nvs_handle_t nvs;
    esp_err_t err = nvs_open("gotchi", NVS_READWRITE, &nvs);
    if (err != ESP_OK) {
        ESP_LOGW(TAG, "Failed to open NVS for writing");
        return;
    }
    
    nvs_set_i32(nvs, "xp", getXPSystem().getXP());
    nvs_set_i32(nvs, "level", getXPSystem().getLevel());
    nvs_set_u32(nvs, "hs_cnt", _handshakesCaptured);
    nvs_commit(nvs);
    nvs_close(nvs);
    
    getXPSystem().saveToNVS();
    getAchievementSystem().saveToNVS();
    getNetworkDatabase().saveToNVS();
    
    ESP_LOGI(TAG, "Saved to NVS: XP=%d, Level=%d", 
        (int)getXPSystem().getXP(), (int)getXPSystem().getLevel());
}

void init() {
    if (_initialized) return;

    ESP_LOGI(TAG, "Initializing StackChan-Gotchi...");

    esp_err_t ret = nvs_flash_init();
    if (ret == ESP_ERR_NVS_NO_FREE_PAGES || ret == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        ESP_LOGW(TAG, "NVS flash needs recovery, erasing...");
        nvs_flash_erase();
        ret = nvs_flash_init();
    }
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "NVS flash init failed: %d", ret);
    }

    // Load XP and achievements from NVS (doesn't require storage)
    getXPSystem().loadFromNVS();
    getAchievementSystem().loadFromNVS();
    
    // Load handshake count from NVS
    nvs_handle_t nvs;
    if (nvs_open("gotchi", NVS_READONLY, &nvs) == ESP_OK) {
        uint32_t savedHs = 0;
        if (nvs_get_u32(nvs, "hs_cnt", &savedHs) == ESP_OK) {
            _handshakesCaptured = savedHs;
            ESP_LOGI(TAG, "Loaded handshake count: %u", (unsigned)_handshakesCaptured);
        }
        nvs_close(nvs);
    }
    
    getXPSystem().init();
    getAchievementSystem().init();
    getGpsManager().init();
    getWifiScanner().init();
    getBLEScanner().init();
    
    // Handshake capture handled via getHandshakes() in app_gotchi

    if (initStorage()) {
        // Load networks from storage (requires storage to be initialized first)
        getNetworkDatabase().loadFromNVS();
        
        if (loadConfig(_config)) {
            ESP_LOGI(TAG, "Config loaded from file");
        } else {
            ESP_LOGI(TAG, "No config file or parse error - using defaults and saving");
            updateConfig(_config);
        }
    }

    _startTime = GetHAL().millis();
    _initialized = true;
    
    // Apply default startup mode from config
    Mode startMode = Mode::SCOUT;
    if (strcmp(_config.defaultMode, "SCOUT") == 0 || strlen(_config.defaultMode) == 0) startMode = Mode::SCOUT;
    else if (strcmp(_config.defaultMode, "HUNT") == 0) startMode = Mode::HUNT;
    else if (strcmp(_config.defaultMode, "WARDIVE") == 0) startMode = Mode::WARDIVE;
    else if (strcmp(_config.defaultMode, "SPECTRUM") == 0) startMode = Mode::SPECTRUM;
    else if (strcmp(_config.defaultMode, "BLE_SCAN") == 0) startMode = Mode::BLE_SCAN;
    else if (strcmp(_config.defaultMode, "IDLE") == 0) startMode = Mode::IDLE;
    setMode(startMode);

    ESP_LOGI(TAG, "StackChan-Gotchi initialized in %s mode", getModeName(startMode));
}

void update() {
    if (!_initialized) return;

    getGpsManager().update();
    getModeManager().update();

    uint32_t now = GetHAL().millis();
    uint32_t uptime = (now - _startTime) / 1000;

    // Uptime XP: +1 XP per minute (track via minute counter to avoid modulo timing issues)
    uint32_t uptimeMinutes = uptime / 60;
    if (uptimeMinutes > _lastUptimeMinute) {
        int32_t minutesElapsed = uptimeMinutes - _lastUptimeMinute;
        _lastUptimeMinute = uptimeMinutes;
        addXP(minutesElapsed * 1);
    }
    
    // Network XP: +1 XP per minute if networks found
    if (getNetworkDatabase().getNetworksFound() > 0 && (now - _lastNetworkXpTime) >= 60000) {
        _lastNetworkXpTime = now;
        addXP(1);
    }
    
    // Handshake XP: +25 XP per handshake (check for new handshakes)
    int currentHandshakes = getHandshakeParser().getCapturedCount();
    if (currentHandshakes > (int)_handshakesCaptured) {
        int newHandshakes = currentHandshakes - _handshakesCaptured;
        _handshakesCaptured = currentHandshakes;
        addXP(newHandshakes * 25);
        ESP_LOGI(TAG, "New handshake(s)! Awarded %d XP", newHandshakes * 25);
    }
    
    // Channel XP: +5 XP for each unique channel visited
    uint16_t channelsVisited = getWifiScanner().getChannelsVisitedMask();
    uint16_t newChannels = channelsVisited & ~_lastTrackedChannels;
    int newChannelCount = __builtin_popcount(newChannels);
    if (newChannelCount > 0) {
        _lastTrackedChannels = channelsVisited;
        addXP(newChannelCount * 5);
        ESP_LOGI(TAG, "New channel(s) visited! Awarded %d XP", newChannelCount * 5);
    }
    
    // BLE XP: +2 XP per new BLE device
    int currentBLEDevices = getNetworkDatabase().getBLEDeviceCount();
    if (currentBLEDevices > _lastTrackedBLECount) {
        int newDevices = currentBLEDevices - _lastTrackedBLECount;
        _lastTrackedBLECount = currentBLEDevices;
        addXP(newDevices * 2);
        ESP_LOGI(TAG, "New BLE device(s)! Awarded %d XP", newDevices * 2);
    }
    
    // Save networks periodically (every 60 seconds) if storage available
    if (hasStorage() && getNetworkDatabase().getNetworkCount() > 0) {
        if (_lastNetworkSaveTime == 0) _lastNetworkSaveTime = now;
        if (now - _lastNetworkSaveTime > 60000) {
            getNetworkDatabase().saveToNVS();
            _lastNetworkSaveTime = now;
        }
    }
    
    // WARDIVE mode: Save new networks with GPS coordinates to wardrive.csv
    if (getCurrentMode() == Mode::WARDIVE && hasStorage()) {
        GPSData gps = getGpsManager().getData();
        if (gps.valid && gps.fixQuality > 0) {
            if (_lastWardiveCSVSave == 0) _lastWardiveCSVSave = now;
            if (now - _lastWardiveCSVSave > 30000) {  // Every 30 seconds
                _lastWardiveCSVSave = now;
                auto networks = getNetworkDatabase().getNetworks();
                int savedCount = 0;
                for (const auto& net : networks) {
                    // Build uint64 key from BSSID for deduplication
                    uint64_t bssidKey = 0;
                    for (int i = 0; i < 6; i++) {
                        bssidKey = (bssidKey << 8) | net.bssid[i];
                    }
                    if (_savedBSSIDs.find(bssidKey) == _savedBSSIDs.end()) {
                        _savedBSSIDs.insert(bssidKey);
                        appendToWardriveCSV(net, gps);
                        savedCount++;
                    }
                }
                if (savedCount > 0) {
                    ESP_LOGI(TAG, "WARDIVE: Saved %d new networks with GPS (%.6f, %.6f)",
                             savedCount, gps.latitude, gps.longitude);
                }
            }
        }
    } else {
        // Clear dedup set when leaving WARDIVE mode
        if (!_savedBSSIDs.empty()) {
            _savedBSSIDs.clear();
        }
    }
}

void shutdown() {
    if (!_initialized) return;

    getModeManager().shutdown();
    saveToNVS();
    
    _initialized = false;

    ESP_LOGI(TAG, "StackChan-Gotchi shutdown");
}

void setMode(Mode mode) {
    getModeManager().setMode(mode);
    _sessionStartTime = GetHAL().millis();
    _sessionStartXP = getXPSystem().getXP();
}

Mode getCurrentMode() {
    return getModeManager().getCurrentMode();
}

void setMood(Mood mood) {
    getModeManager().setMood(mood);
}

Mood getCurrentMood() {
    return getModeManager().getCurrentMood();
}

Stats getStats() {
    Stats stats;
    
    // Core XP
    stats.xp = getXPSystem().getXP();
    stats.level = getXPSystem().getLevel();
    stats.xpToNextLevel = getXPSystem().getXPToNextLevel();
    stats.xpToMaxLevel = getXPSystem().getXPToMaxLevel();
    stats.levelTitle = getXPSystem().getLevelTitle();
    stats.prestige = getXPSystem().getPrestige();
    stats.progressPercent = getXPSystem().getXPProgress();
    
    // Discovery stats
    stats.networksFound = getNetworkDatabase().getNetworksFound();
    stats.handshakesCaptured = _handshakesCaptured;
    stats.bleDevicesFound = getNetworkDatabase().getBLEDeviceCount();
    stats.channelsScanned = getWifiScanner().getChannelsScanned();
    
    // Achievement stats
    stats.achievementCount = getAchievementSystem().getAchievementCount();
    stats.achievementXP = 0;
    
    // Time stats
    stats.uptimeSeconds = (GetHAL().millis() - _startTime) / 1000;
    stats.sessionTimeSeconds = (GetHAL().millis() - _sessionStartTime) / 1000;
    stats.totalSessions = 1;
    
    // XP stats
    stats.sessionXPGain = getXPSystem().getXP() - _sessionStartXP;
    stats.totalXPGained = getXPSystem().getXP();
    
    // Daily challenge
    ChallengeInfo challenge;
    stats.dailyChallengeActive = getAchievementSystem().getDailyChallenge(challenge);
    stats.dailyChallengeName = challenge.name;
    stats.dailyChallengeComplete = false;
    
    // System
    stats.currentChannel = getWifiScanner().getCurrentChannel();
    stats.freeHeap = heap_caps_get_free_size(MALLOC_CAP_8BIT);
    if (_minHeapSession == 0 || stats.freeHeap < _minHeapSession) {
        _minHeapSession = stats.freeHeap;
    }
    stats.minHeap = _minHeapSession;
    
    // GPS data
    GPSData gps = getGpsManager().getData();
    stats.gpsValid = gps.valid;
    stats.gpsSatellites = gps.satellites;
    stats.gpsLat = gps.latitude;
    stats.gpsLon = gps.longitude;
    
    return stats;
}

GotchiConfig getConfig() {
    return _config;
}

void updateConfig(const GotchiConfig& config) {
    _config = config;
    ESP_LOGI(TAG, "updateConfig: huntEnabled=%d, rogueEnabled=%d", config.huntEnabled, config.rogueEnabled);
    if (hasStorage()) {
        ESP_LOGI(TAG, "Storage available, saving config...");
        bool result = saveConfig(_config);
        ESP_LOGI(TAG, "Config save result: %s", result ? "OK" : "FAILED");
    } else {
        ESP_LOGW(TAG, "No storage - config not persisted!");
    }
}

void addXP(int32_t amount) {
    if (!_initialized) return;
    if (amount <= 0) return;
    
    float modeMultiplier = getModeInfo(getCurrentMode()).xpMultiplier;
    float prestigeMultiplier = getXPSystem().getXPMultiplier();
    int32_t effectiveAmount = (int32_t)(amount * modeMultiplier * prestigeMultiplier);
    getXPSystem().addXP(effectiveAmount);
}

std::vector<NetworkInfo> getNetworks() {
    return getNetworkDatabase().getNetworks();
}

int getNetworkCount() {
    return getNetworkDatabase().getNetworkCount();
}

std::vector<HandshakeInfo> getHandshakes() {
    return getHandshakeParser().getCapturedHandshakes();
}

int getHandshakeCount() {
    return getHandshakeParser().getCapturedCount();
}

bool hasCompleteHandshake(const uint8_t* bssid) {
    return getNetworkDatabase().hasCompleteHandshake(bssid);
}

std::vector<ChannelInfo> getChannelAnalysis() {
    return getNetworkDatabase().getChannelAnalysis();
}

void startSniff() {
    getWifiScanner().startSniff();
}

void stopSniff() {
    getWifiScanner().stopSniff();
}

void startRogue() {
    getModeManager().setMode(Mode::ROGUE);
}

void stopRogue() {
    if (getCurrentMode() == Mode::ROGUE) {
        getModeManager().setMode(Mode::SCOUT);
    }
}

bool isBeaconSpamming() {
    return getModeManager().isBeaconSpamming();
}

void startConfigMode() {
    getModeManager().setMode(Mode::CONFIG);
}

void stopConfigMode() {
    getModeManager().setMode(Mode::SCOUT);
}

bool isConfigMode() {
    return getModeManager().isConfigModeActive();
}

std::vector<BLEDeviceInfo> getBLEDevices() {
    return getNetworkDatabase().getBLEDevices();
}

void startBLEScan() {
    getBLEScanner().startScan();
}

void stopBLEScan() {
    getBLEScanner().stopScan();
}

int getBLEDeviceCount() {
    return getNetworkDatabase().getBLEDeviceCount();
}

bool isDeepThoughtUnlocked() {
    return getXPSystem().getLevel() >= 5;
}

uint8_t getPrestige() {
    return getXPSystem().getPrestige();
}

bool shouldShowHuntDisclaimer() {
    return !_huntDisclaimerShown;
}

void acknowledgeHuntDisclaimer() {
    _huntDisclaimerShown = true;
}

bool isHuntEnabled() {
    return getConfig().huntEnabled;
}

bool isRogueEnabled() {
    return getConfig().rogueEnabled;
}

bool isSilentMode() {
    return getConfig().silentMode;
}

uint32_t getAchievementsBitmask() {
    return getAchievementSystem().getAchievementsBitmask();
}

bool getDailyChallenge(ChallengeInfo& challenge) {
    return getAchievementSystem().getDailyChallenge(challenge);
}

bool completeDailyChallenge() {
    return getAchievementSystem().completeDailyChallenge();
}

//=============================================================================
// HOME NETWORK
//=============================================================================
const char* getHomeSSID() {
    return _config.homeSSID;
}

const char* getHomePassword() {
    return _config.homePassword;
}

void setHomeNetwork(const char* ssid, const char* password) {
    if (ssid) strncpy(_config.homeSSID, ssid, 32);
    _config.homeSSID[32] = '\0';
    if (password) strncpy(_config.homePassword, password, 64);
    _config.homePassword[64] = '\0';
    updateConfig(_config);
}

bool startHomeNetConnection() {
    return getModeManager().startHomeNetConnection();
}

void stopHomeNetConnection() {
    getModeManager().stopHomeNetConnection();
}

bool startWardriveUpload() {
    ESP_LOGI(TAG, "Starting wardrive upload process...");
    
    if (!hasStorage()) {
        ESP_LOGE(TAG, "No storage available for upload");
        return false;
    }
    
    const char* csvPath = getWardriveCSVPath();
    if (!fileExists("/wardrive.csv")) {
        ESP_LOGW(TAG, "No wardrive.csv to upload");
        return false;
    }
    
    char result[256];
    bool wigleOk = false;
    bool wpasecOk = false;
    
    // Upload to WiGLE
    if (strlen(_config.wigleApiKey) > 0) {
        ESP_LOGI(TAG, "Uploading to WiGLE...");
        wigleOk = uploadToWigle("/wardrive.csv", _config.wigleApiKey, _config.wigleUsername, result, sizeof(result));
        ESP_LOGI(TAG, "WiGLE upload %s: %s", wigleOk ? "OK" : "FAILED", result);
    }
    
    // Upload handshakes to WPA-Sec
    if (strlen(_config.wpasecKey) > 0) {
        auto handshakeFiles = getHandshakeFiles();
        for (const auto& file : handshakeFiles) {
            char hsPath[128];
            snprintf(hsPath, sizeof(hsPath), "/handshakes/%s", file);
            ESP_LOGI(TAG, "Uploading handshake to WPA-Sec: %s", file);
            wpasecOk = uploadToWpasec(hsPath, _config.wpasecKey, result, sizeof(result));
            ESP_LOGI(TAG, "WPA-Sec upload %s: %s", wpasecOk ? "OK" : "FAILED", result);
        }
        freeHandshakeFiles(handshakeFiles);
    }
    
    return wigleOk || wpasecOk;
}

}

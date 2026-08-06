/*
 * SPDX-FileCopyrightText: 2026 StackChan-Gotchi
 * SPDX-License-Identifier: MIT
 */
#include "storage.h"
#include "gotchi.h"
#include <ArduinoJson.hpp>
#include <esp_log.h>
#include <stdio.h>
#include <string.h>
#include <string>
#include <sys/types.h>
#include <sys/stat.h>
#include <errno.h>
#include <dirent.h>
#include <esp_vfs_fat.h>
#include <driver/spi_common.h>
#include <driver/spi_master.h>
#include <esp_spiffs.h>
#include <esp_http_client.h>
#include <mbedtls/base64.h>
#include <esp_heap_caps.h>

static const char* TAG = "gotchi_storage";
static bool _sdAvailable = false;
static bool _storageInitialized = false;
static wl_handle_t _wlHandle = WL_INVALID_HANDLE;
static bool _fsMounted = false;
static bool _useFlash = false;

static const char* MOUNT_POINT = "/sdcard";

namespace gotchi {

static int mkdir_recursive(const char* path) {
    char tmp[256];
    char* p = nullptr;
    size_t len;
    
    snprintf(tmp, sizeof(tmp), "%s", path);
    len = strlen(tmp);
    if (len > 0 && tmp[len - 1] == '/') {
        tmp[len - 1] = 0;
    }
    
    for (p = tmp + 1; *p; p++) {
        if (*p == '/') {
            *p = 0;
            if (mkdir(tmp, 0775) != 0 && errno != EEXIST) {
                return -1;
            }
            *p = '/';
        }
    }
    
    if (mkdir(tmp, 0775) != 0 && errno != EEXIST) {
        return -1;
    }
    
    return 0;
}

bool initStorage() {
    if (_storageInitialized) return _sdAvailable;
    
    ESP_LOGI(TAG, "Initializing storage...");
    
    // SPI bus is already initialized by LCD driver
    // Just log that we're using the shared bus
    ESP_LOGI(TAG, "Using SPI bus (shared with LCD)");
    
    // Add small delay to allow SD card to stabilize after power-on
    vTaskDelay(pdMS_TO_TICKS(50));
    
    esp_err_t ret;
    
    sdmmc_host_t host = SDSPI_HOST_DEFAULT();
    host.slot = SPI3_HOST;
    host.max_freq_khz = 200000;

    sdspi_device_config_t slot_config = {
        .host_id = SPI3_HOST,
        .gpio_cs = GPIO_NUM_4,
        .gpio_cd = GPIO_NUM_NC,
        .gpio_wp = GPIO_NUM_NC,
        .gpio_int = GPIO_NUM_NC,
    };

    esp_vfs_fat_mount_config_t mount_config = {
        .format_if_mount_failed = true,
        .max_files = 10,
        .allocation_unit_size = 4096
    };

    ESP_LOGI(TAG, "Mounting SD card on SPI3...");
    
    ret = esp_vfs_fat_sdspi_mount(MOUNT_POINT, &host, &slot_config, &mount_config, NULL);
    
    if (ret == ESP_OK) {
        _sdAvailable = true;
        _fsMounted = true;
        _useFlash = false;
        ESP_LOGI(TAG, "SD card mounted successfully!");
    } else {
        ESP_LOGW(TAG, "SD card mount failed: %s (this may be expected if LCD uses SPI)", esp_err_to_name(ret));
        
        ESP_LOGI(TAG, "Trying internal flash FATFS partition...");
        
        ret = esp_vfs_fat_spiflash_mount_rw_wl(MOUNT_POINT, "storage", &mount_config, &_wlHandle);
        
        if (ret == ESP_OK) {
            _sdAvailable = true;
            _fsMounted = true;
            _useFlash = true;
            ESP_LOGI(TAG, "Using internal flash FATFS partition");
        } else {
            ESP_LOGE(TAG, "Flash partition mount failed: %s", esp_err_to_name(ret));
            _sdAvailable = false;
        }
    }

    _storageInitialized = true;
    
    if (_sdAvailable) {
        ESP_LOGI(TAG, "Storage initialization complete (type: %s)", _useFlash ? "flash" : "SD card");
    } else {
        ESP_LOGW(TAG, "Storage initialization failed - using NVS only");
    }
    
    return _sdAvailable;
}

void deinitStorage() {
    if (_fsMounted && _sdAvailable) {
        if (_useFlash) {
            esp_vfs_fat_spiflash_unmount_rw_wl(MOUNT_POINT, _wlHandle);
        } else {
            esp_vfs_fat_sdcard_unmount(MOUNT_POINT, NULL);
        }
        _fsMounted = false;
    }
    
    _storageInitialized = false;
    _sdAvailable = false;
}

bool hasStorage() {
    return _sdAvailable;
}

bool loadConfig(GotchiConfig& config) {
    if (!_sdAvailable) return false;
    
    char path[128];
    snprintf(path, sizeof(path), "%s/config.json", MOUNT_POINT);
    
    FILE* f = fopen(path, "r");
    if (!f) {
        ESP_LOGI(TAG, "Config file not found, using defaults");
        return false;
    }
    
    // Read file content
    fseek(f, 0, SEEK_END);
    long fileSize = ftell(f);
    fseek(f, 0, SEEK_SET);
    
    char* jsonBuffer = (char*)malloc(fileSize + 1);
    if (!jsonBuffer) {
        fclose(f);
        return false;
    }
    
    size_t bytesRead = fread(jsonBuffer, 1, fileSize, f);
    jsonBuffer[bytesRead] = '\0';
    fclose(f);
    
    // Parse JSON
    ArduinoJson::JsonDocument doc;
    ArduinoJson::DeserializationError error = ArduinoJson::deserializeJson(doc, jsonBuffer);
    free(jsonBuffer);
    
    if (error) {
        ESP_LOGW(TAG, "Config JSON parse failed: %s - deleting corrupted file", error.c_str());
        unlink(path);
        return false;
    }
    
    // Load values with defaults
    if (doc["defaultMode"].is<const char*>()) {
        strncpy(config.defaultMode, doc["defaultMode"].as<const char*>(), 15);
        config.defaultMode[15] = '\0';
    }
    if (doc["neonBrightness"].is<int>()) {
        config.neonBrightness = doc["neonBrightness"].as<int>();
    }
    if (doc["headSpeed"].is<int>()) {
        config.headSpeed = doc["headSpeed"].as<int>();
    }
    if (doc["autoRotateModes"].is<bool>()) {
        config.autoRotateModes = doc["autoRotateModes"].as<bool>();
    }
    if (doc["audioEnabled"].is<bool>()) {
        config.audioEnabled = doc["audioEnabled"].as<bool>();
    }
    if (doc["wigleApiKey"].is<const char*>()) {
        strncpy(config.wigleApiKey, doc["wigleApiKey"].as<const char*>(), 127);
        config.wigleApiKey[127] = '\0';
    }
    if (doc["wigleUsername"].is<const char*>()) {
        strncpy(config.wigleUsername, doc["wigleUsername"].as<const char*>(), 63);
        config.wigleUsername[63] = '\0';
    }
    if (doc["wpasecKey"].is<const char*>()) {
        strncpy(config.wpasecKey, doc["wpasecKey"].as<const char*>(), 127);
        config.wpasecKey[127] = '\0';
    }
    if (doc["autoWigleUpload"].is<bool>()) {
        config.autoWigleUpload = doc["autoWigleUpload"].as<bool>();
    }
    if (doc["autoWpasecUpload"].is<bool>()) {
        config.autoWpasecUpload = doc["autoWpasecUpload"].as<bool>();
    }
    if (doc["logRotationDays"].is<int>()) {
        config.logRotationDays = doc["logRotationDays"].as<int>();
    }
    if (doc["maxNetworks"].is<int>()) {
        config.maxNetworks = doc["maxNetworks"].as<int>();
    }
    if (doc["huntDisclaimerShown"].is<bool>()) {
        config.huntDisclaimerShown = doc["huntDisclaimerShown"].as<bool>();
    }
    if (doc["huntEnabled"].is<bool>()) {
        config.huntEnabled = doc["huntEnabled"].as<bool>();
    }
    if (doc["rogueEnabled"].is<bool>()) {
        config.rogueEnabled = doc["rogueEnabled"].as<bool>();
    }
    if (doc["silentMode"].is<bool>()) {
        config.silentMode = doc["silentMode"].as<bool>();
    }
    if (doc["homeSSID"].is<const char*>()) {
        strncpy(config.homeSSID, doc["homeSSID"].as<const char*>(), 32);
        config.homeSSID[32] = '\0';
    }
    if (doc["homePassword"].is<const char*>()) {
        strncpy(config.homePassword, doc["homePassword"].as<const char*>(), 64);
        config.homePassword[64] = '\0';
    }
    
    ESP_LOGI(TAG, "Config loaded from JSON");
    return true;
}

bool saveConfig(const GotchiConfig& config) {
    if (!_sdAvailable) return false;
    
    char path[128];
    snprintf(path, sizeof(path), "%s/config.json", MOUNT_POINT);
    
    ArduinoJson::JsonDocument doc;
    doc["defaultMode"] = config.defaultMode;
    doc["neonBrightness"] = config.neonBrightness;
    doc["headSpeed"] = config.headSpeed;
    doc["autoRotateModes"] = config.autoRotateModes;
    doc["audioEnabled"] = config.audioEnabled;
    doc["wigleApiKey"] = config.wigleApiKey;
    doc["wigleUsername"] = config.wigleUsername;
    doc["wpasecKey"] = config.wpasecKey;
    doc["autoWigleUpload"] = config.autoWigleUpload;
    doc["autoWpasecUpload"] = config.autoWpasecUpload;
    doc["logRotationDays"] = config.logRotationDays;
    doc["maxNetworks"] = config.maxNetworks;
    doc["huntDisclaimerShown"] = config.huntDisclaimerShown;
    doc["huntEnabled"] = config.huntEnabled;
    doc["rogueEnabled"] = config.rogueEnabled;
    doc["silentMode"] = config.silentMode;
    doc["homeSSID"] = config.homeSSID;
    doc["homePassword"] = config.homePassword;
    
    // Serialize to string first, then write to file
    std::string jsonStr;
    ArduinoJson::serializeJson(doc, jsonStr);
    
    FILE* f = fopen(path, "w");
    if (!f) {
        ESP_LOGE(TAG, "Config save failed: can't open %s (errno=%d: %s), flash_type=%s",
                 path, errno, strerror(errno), _useFlash ? "flash" : "SD");
        return false;
    }
    
    fprintf(f, "%s", jsonStr.c_str());
    fclose(f);
    
    ESP_LOGI(TAG, "Config saved to JSON");
    return true;
}

bool saveNetworks(const std::vector<NetworkInfo>& networks) {
    if (!_sdAvailable) return false;
    
    char dir_path[128];
    snprintf(dir_path, sizeof(dir_path), "%s/networks", MOUNT_POINT);
    mkdir_recursive(dir_path);
    
    char path[128];
    snprintf(path, sizeof(path), "%s/networks.json", MOUNT_POINT);
    
    ArduinoJson::JsonDocument doc;
    ArduinoJson::JsonArray arr = doc.add<ArduinoJson::JsonArray>();
    
    for (size_t i = 0; i < networks.size() && i < 200; i++) {
        ArduinoJson::JsonObject obj = arr.add<ArduinoJson::JsonObject>();
        obj["ssid"] = networks[i].ssid;
        
        char bssidStr[18];
        snprintf(bssidStr, sizeof(bssidStr), "%02x%02x%02x%02x%02x%02x",
            networks[i].bssid[0], networks[i].bssid[1], networks[i].bssid[2],
            networks[i].bssid[3], networks[i].bssid[4], networks[i].bssid[5]);
        obj["bssid"] = bssidStr;
        obj["rssi"] = networks[i].rssi;
        obj["channel"] = networks[i].channel;
    }
    
    std::string jsonStr;
    ArduinoJson::serializeJson(doc, jsonStr);
    
    FILE* f = fopen(path, "w");
    if (!f) return false;
    
    fprintf(f, "%s", jsonStr.c_str());
    fclose(f);
    
    ESP_LOGI(TAG, "Saved %d networks to storage", (int)networks.size());
    return true;
}

int loadNetworks(std::vector<NetworkInfo>& networks) {
    if (!_sdAvailable) return 0;
    
    char path[128];
    snprintf(path, sizeof(path), "%s/networks.json", MOUNT_POINT);
    
    FILE* f = fopen(path, "r");
    if (!f) return 0;
    
    fseek(f, 0, SEEK_END);
    long fileSize = ftell(f);
    fseek(f, 0, SEEK_SET);
    
    if (fileSize <= 0) {
        fclose(f);
        return 0;
    }
    
    char* jsonBuffer = (char*)malloc(fileSize + 1);
    if (!jsonBuffer) {
        fclose(f);
        return 0;
    }
    
    size_t bytesRead = fread(jsonBuffer, 1, fileSize, f);
    jsonBuffer[bytesRead] = '\0';
    fclose(f);
    
    ArduinoJson::JsonDocument doc;
    ArduinoJson::DeserializationError error = ArduinoJson::deserializeJson(doc, jsonBuffer);
    free(jsonBuffer);
    
    if (error) {
        ESP_LOGW(TAG, "Networks JSON parse failed: %s", error.c_str());
        unlink(path);
        return 0;
    }
    
    networks.clear();
    
    if (!doc.is<ArduinoJson::JsonArray>()) {
        ESP_LOGW(TAG, "Invalid networks JSON format");
        return 0;
    }
    
    ArduinoJson::JsonArray arr = doc.as<ArduinoJson::JsonArray>();
    for (auto obj : arr) {
        NetworkInfo net;
        memset(net.ssid, 0, 33);
        
        if (obj["ssid"].is<const char*>()) {
            strncpy(net.ssid, obj["ssid"].as<const char*>(), 32);
        }
        
        if (obj["bssid"].is<const char*>()) {
            const char* bssidStr = obj["bssid"].as<const char*>();
            sscanf(bssidStr, "%02hhx:%02hhx:%02hhx:%02hhx:%02hhx:%02hhx",
                &net.bssid[0], &net.bssid[1], &net.bssid[2],
                &net.bssid[3], &net.bssid[4], &net.bssid[5]);
        }
        
        net.rssi = obj["rssi"].is<int>() ? obj["rssi"].as<int>() : -100;
        net.channel = obj["channel"].is<int>() ? obj["channel"].as<uint8_t>() : 1;
        net.isHidden = false;
        net.hasCapture = false;
        net.lastSeen = 0;
        
        networks.push_back(net);
    }
    
    ESP_LOGI(TAG, "Loaded %d networks from storage", (int)networks.size());
    return networks.size();
}

bool saveNetworkToCSV(const NetworkInfo& net, const GPSData& gps) {
    if (!_sdAvailable) return false;
    
    char dir_path[128];
    snprintf(dir_path, sizeof(dir_path), "%s/wardriving", MOUNT_POINT);
    mkdir_recursive(dir_path);
    
    char path[128];
    snprintf(path, sizeof(path), "%s/wardrive.csv", MOUNT_POINT);
    
    // Check if file exists — write header if new
    bool isNew = false;
    FILE* check = fopen(path, "r");
    if (!check) {
        isNew = true;
    } else {
        fclose(check);
    }
    
    FILE* f = fopen(path, "a");
    if (!f) return false;
    
    if (isNew) {
        // WiGLE-compatible CSV header
        fprintf(f, "MAC,SSID,AuthMode,FirstSeen,Channel,RSSI,CurrentLatitude,CurrentLongitude,AltitudeMeters,AccuracyMeters,Type\n");
    }
    
    // WiGLE CSV format: MAC,SSID,AuthMode,FirstSeen,Channel,RSSI,CurrentLatitude,CurrentLongitude,AltitudeMeters,AccuracyMeters,Type
    // AuthMode: 1=OPEN, 2=WPA, 3=WPA2
    // Type: WIFI
    // FirstSeen: ISO 8601 date (use simple format for embedded)
    char firstSeen[32];
    snprintf(firstSeen, sizeof(firstSeen), "2026-01-01T00:00:00Z");  // Placeholder — no RTC yet
    
    fprintf(f, "%02x:%02x:%02x:%02x:%02x:%02x,%s,%d,%s,%d,%d,%.6f,%.6f,%.1f,%.1f,WIFI\n",
        net.bssid[0], net.bssid[1], net.bssid[2], net.bssid[3], net.bssid[4], net.bssid[5],
        net.ssid,
        (int)net.authMode,
        firstSeen,
        (int)net.channel,
        (int)net.rssi,
        gps.latitude, gps.longitude,
        gps.altitude, 30.0f);  // AccuracyMeters: 30 default for consumer GPS
    
    fclose(f);
    return true;
}

const char* getWardriveCSVPath() {
    static char _wardrivePath[128] = {0};
    if (_wardrivePath[0] == '\0') {
        snprintf(_wardrivePath, sizeof(_wardrivePath), "%s/wardrive.csv", MOUNT_POINT);
    }
    return _wardrivePath;
}

bool saveHandshake(const uint8_t* data, size_t len, const char* ssid, const uint8_t* bssid) {
    if (!_sdAvailable) return false;
    
    char dir_path[128];
    snprintf(dir_path, sizeof(dir_path), "%s/handshakes", MOUNT_POINT);
    mkdir_recursive(dir_path);
    
    char filename[128];
    snprintf(filename, sizeof(filename), "%s/handshakes/%s_%02x%02x%02x%02x%02x%02x.hccapx",
        MOUNT_POINT, ssid, bssid[0], bssid[1], bssid[2], bssid[3], bssid[4], bssid[5]);
    
    FILE* f = fopen(filename, "wb");
    if (!f) return false;
    
    fwrite(data, 1, len, f);
    fclose(f);
    return true;
}

int getStoredHandshakeCount() {
    if (!_sdAvailable) return 0;
    
    char path[128];
    snprintf(path, sizeof(path), "%s/handshakes", MOUNT_POINT);
    
    int count = 0;
    DIR* dir = opendir(path);
    if (!dir) return 0;
    
    struct dirent* entry;
    while ((entry = readdir(dir)) != NULL) {
        if (strstr(entry->d_name, ".hccapx")) count++;
    }
    closedir(dir);
    
    return count;
}

// Returns list of handshake files (caller must free each string)
// IMPORTANT: Call freeHandshakeFiles() to release memory after use
std::vector<char*> getHandshakeFiles() {
    std::vector<char*> files;
    if (!_sdAvailable) return files;
    
    char path[128];
    snprintf(path, sizeof(path), "%s/handshakes", MOUNT_POINT);
    
    DIR* dir = opendir(path);
    if (!dir) return files;
    
    struct dirent* entry;
    while ((entry = readdir(dir)) != NULL) {
        if (strstr(entry->d_name, ".hccapx")) {
            char* name = strdup(entry->d_name);
            files.push_back(name);
        }
    }
    closedir(dir);
    
    return files;
}

// Free memory allocated by getHandshakeFiles()
void freeHandshakeFiles(std::vector<char*>& files) {
    for (auto& f : files) {
        free(f);
    }
    files.clear();
}

bool deleteHandshake(const char* filename) {
    if (!_sdAvailable) return false;
    
    char path[128];
    snprintf(path, sizeof(path), "%s/handshakes/%s", MOUNT_POINT, filename);
    
    return unlink(path) == 0;
}

bool exportWardriveCSV(const std::vector<NetworkInfo>& networks, const char* filename) {
    if (!_sdAvailable) return false;
    
    char dir_path[128];
    snprintf(dir_path, sizeof(dir_path), "%s/wardriving", MOUNT_POINT);
    mkdir_recursive(dir_path);
    
    char path[128];
    snprintf(path, sizeof(path), "%s/wardriving/%s", MOUNT_POINT, filename);
    
    FILE* f = fopen(path, "w");
    if (!f) return false;
    
    fprintf(f, "SSID,BSSID,RSSI,Channel,Latitude,Longitude,Timestamp\n");
    
    for (const auto& net : networks) {
        fprintf(f, "%s,%02x:%02x:%02x:%02x:%02x:%02x,%d,%d,0,0,0\n",
            net.ssid,
            net.bssid[0], net.bssid[1], net.bssid[2], net.bssid[3], net.bssid[4], net.bssid[5],
            (int)net.rssi, (int)net.channel);
    }
    
    fclose(f);
    return true;
}

bool appendToWardriveCSV(const NetworkInfo& net, const GPSData& gps) {
    return saveNetworkToCSV(net, gps);
}

void logToFile(const char* message) {
    if (!_sdAvailable) return;
    
    char dir_path[128];
    snprintf(dir_path, sizeof(dir_path), "%s/logs", MOUNT_POINT);
    mkdir_recursive(dir_path);
    
    char path[128];
    time_t now = time(NULL);
    struct tm* tm_info = localtime(&now);
    char filename[32];
    strftime(filename, sizeof(filename), "gotchi_%Y%m%d.log", tm_info);
    
    snprintf(path, sizeof(path), "%s/logs/%s", MOUNT_POINT, filename);
    
    FILE* f = fopen(path, "a");
    if (!f) return;
    
    char timestamp[32];
    strftime(timestamp, sizeof(timestamp), "%Y-%m-%d %H:%M:%S", tm_info);
    fprintf(f, "[%s] %s\n", timestamp, message);
    
    fclose(f);
}

void rotateLogs() {
    if (!_sdAvailable) return;
    
    char logs_dir[128];
    snprintf(logs_dir, sizeof(logs_dir), "%s/logs", MOUNT_POINT);
    
    DIR* dir = opendir(logs_dir);
    if (!dir) return;
    
    struct dirent* entry;
    while ((entry = readdir(dir)) != NULL) {
        if (strstr(entry->d_name, "gotchi_") && strstr(entry->d_name, ".log")) {
            char path[512];
            snprintf(path, sizeof(path), "%s/%s", logs_dir, entry->d_name);
            
            struct stat st;
            if (stat(path, &st) == 0) {
                time_t age = time(NULL) - st.st_mtime;
                if (age > (7 * 24 * 60 * 60)) {
                    unlink(path);
                }
            }
        }
    }
    closedir(dir);
}

// Stub: WiFi handshake upload to pwnagotchi-compatible server
// TODO: Implement HTTP upload to pwnagotchi web interface
bool uploadToWpasec(const char* handshakeFile, const char* apiKey, char* result, size_t resultLen) {
    if (!_sdAvailable) {
        if (result) snprintf(result, resultLen, "Storage not available");
        return false;
    }
    
    if (result) snprintf(result, resultLen, "Upload not implemented");
    return false;
}

// Stub: Returns count of cracked passwords
// TODO: Implement hash cracking status tracking
int getCrackedCount() {
    return 0;
}

// Stub: Returns list of cracked passwords
// TODO: Implement hash cracking result storage
std::vector<char*> getCrackedPasswords() {
    std::vector<char*> passwords;
    return passwords;
}

bool uploadToWigle(const char* csvFile, const char* apiKey, const char* username, char* result, size_t resultLen) {
    if (!_sdAvailable) {
        if (result) snprintf(result, resultLen, "Storage not available");
        return false;
    }
    
    char fullPath[256];
    snprintf(fullPath, sizeof(fullPath), "%s%s", MOUNT_POINT, csvFile);
    
    // Check file exists and has content
    struct stat st;
    if (stat(fullPath, &st) != 0) {
        if (result) snprintf(result, resultLen, "CSV file not found");
        return false;
    }
    
    if (st.st_size < 50) {
        if (result) snprintf(result, resultLen, "CSV file too small (empty?)");
        return false;
    }
    
    // Build Basic auth header: base64(APIKEY:)
    char authRaw[160];
    snprintf(authRaw, sizeof(authRaw), "%s:", apiKey);  // WiGLE expects "APIKEY:" format
    char authB64[256];
    size_t olen = 0;
    mbedtls_base64_encode((unsigned char*)authB64, sizeof(authB64), &olen, 
                          (const unsigned char*)authRaw, strlen(authRaw));
    authB64[olen] = '\0';
    
    char authHeader[320];
    snprintf(authHeader, sizeof(authHeader), "Basic %s", authB64);
    
    // Load CSV content into PSRAM buffer
    FILE* f = fopen(fullPath, "r");
    if (!f) {
        if (result) snprintf(result, resultLen, "Cannot open CSV file");
        return false;
    }
    
    size_t fileSize = st.st_size;
    char* body = (char*)heap_caps_malloc(fileSize + 1, MALLOC_CAP_8BIT);
    if (!body) {
        fclose(f);
        if (result) snprintf(result, resultLen, "Memory allocation failed");
        return false;
    }
    
    size_t readLen = fread(body, 1, fileSize, f);
    fclose(f);
    body[readLen] = '\0';
    
    ESP_LOGI(TAG, "Uploading %zu bytes to WiGLE...", readLen);
    
    esp_http_client_config_t clientConfig = {};
    clientConfig.url = "https://api.wigle.net/api/v2/file/upload";
    clientConfig.method = HTTP_METHOD_POST;
    clientConfig.timeout_ms = 30000;
    clientConfig.is_async = false;
    
    esp_http_client_handle_t client = esp_http_client_init(&clientConfig);
    if (!client) {
        free(body);
        if (result) snprintf(result, resultLen, "HTTP client init failed");
        return false;
    }
    
    esp_http_client_set_header(client, "Authorization", authHeader);
    esp_http_client_set_header(client, "Content-Type", "text/csv");
    esp_http_client_set_post_field(client, body, readLen);
    
    esp_err_t err = esp_http_client_perform(client);
    int statusCode = esp_http_client_get_status_code(client);
    
    bool success = false;
    if (err == ESP_OK) {
        if (statusCode == 200 || statusCode == 204) {
            success = true;
            if (result) snprintf(result, resultLen, "OK (HTTP %d)", statusCode);
        } else if (statusCode == 401) {
            if (result) snprintf(result, resultLen, "Auth failed (HTTP 401)");
        } else if (statusCode == 429) {
            if (result) snprintf(result, resultLen, "Rate limited (HTTP 429)");
        } else {
            if (result) snprintf(result, resultLen, "HTTP %d", statusCode);
        }
    } else {
        if (result) snprintf(result, resultLen, "Connection failed: %s", esp_err_to_name(err));
    }
    
    ESP_LOGI(TAG, "WiGLE upload result: %s (HTTP %d)", success ? "OK" : "FAIL", statusCode);
    
    esp_http_client_cleanup(client);
    free(body);
    return success;
}

bool ensureDirectory(const char* path) {
    if (!_sdAvailable) return false;
    
    char full_path[256];
    snprintf(full_path, sizeof(full_path), "%s%s", MOUNT_POINT, path);
    
    return mkdir_recursive(full_path) == 0;
}

bool fileExists(const char* path) {
    if (!_sdAvailable) return false;
    
    char full_path[256];
    snprintf(full_path, sizeof(full_path), "%s%s", MOUNT_POINT, path);
    
    struct stat st;
    return stat(full_path, &st) == 0;
}

int64_t getFileSize(const char* path) {
    if (!_sdAvailable) return -1;
    
    char full_path[256];
    snprintf(full_path, sizeof(full_path), "%s%s", MOUNT_POINT, path);
    
    struct stat st;
    if (stat(full_path, &st) != 0) return -1;
    
    return st.st_size;
}

int64_t getStorageFreeSpace() {
    if (!_sdAvailable) return 0;
    
    FATFS* fs = nullptr;
    DWORD freeClusters;
    FRESULT res = f_getfree("0:", &freeClusters, &fs);
    
    if (res != FR_OK) return 0;
    
    return (int64_t)freeClusters * fs->csize * 512;
}

}
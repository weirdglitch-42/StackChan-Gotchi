/*
 * SPDX-FileCopyrightText: 2026 StackChan-Gotchi
 * SPDX-License-Identifier: MIT
 */
#include "handshake_parser.h"
#include "network_db.h"
#include <esp_log.h>
#include <hal/hal.h>
#include <string.h>

static const char* TAG = "handshake_parser";

namespace gotchi {

HandshakeParser::HandshakeParser() {
}

void HandshakeParser::clear() {
    _pendingHandshakes.clear();
    _capturedHandshakes.clear();
}

int HandshakeParser::findPendingHandshake(const uint8_t* bssid, const uint8_t* clientMac) {
    for (int i = 0; i < (int)_pendingHandshakes.size(); i++) {
        if (memcmp(_pendingHandshakes[i].bssid, bssid, 6) == 0) {
            if (clientMac == nullptr || memcmp(_pendingHandshakes[i].clientMac, clientMac, 6) == 0) {
                return i;
            }
        }
    }
    return -1;
}

void HandshakeParser::completeHandshake(int idx) {
    if (idx < 0 || idx >= (int)_pendingHandshakes.size()) return;
    
    const auto& pending = _pendingHandshakes[idx];
    
    HandshakeInfo finalHs = {};
    strncpy(finalHs.ssid, pending.ssid, 32);
    memcpy(finalHs.bssid, pending.bssid, 6);
    memcpy(finalHs.clientMac, pending.clientMac, 6);
    finalHs.timestamp = GetHAL().millis();
    finalHs.isComplete = true;
    finalHs.messagesGot = 0x0F;  // All 4 messages
    
    if (_capturedHandshakes.size() >= MAX_CAPTURED) {
        _capturedHandshakes.erase(_capturedHandshakes.begin());
    }
    _capturedHandshakes.push_back(finalHs);
    
    ESP_LOGI(TAG, "Complete handshake captured for %s!", finalHs.ssid);
    
    if (_onHandshakeCaptured) {
        _onHandshakeCaptured(finalHs);
    }
    
    _pendingHandshakes.erase(_pendingHandshakes.begin() + idx);
}

void HandshakeParser::processEapolFrame(uint8_t* payload, int len, const uint8_t* srcMac, const uint8_t* dstMac,
                                       const char* ssid, const uint8_t* bssid, int8_t rssi) {
    // The wifi_scanner already stripped the 802.11 header and LLC/SNAP header.
    // payload[0] = first byte of the EAPOL frame.
    // Minimum size: 4 (EAPOL hdr) + 95 (EAPOL-Key body) = 99 bytes
    
    if (len < 99) return;
    
    // EAPOL header
    // payload[0] = Protocol Version (1 = 802.1X-2001, 2 = 802.1X-2004)
    // payload[1] = Packet Type (3 = EAPOL-Key)
    // payload[2:3] = Packet Body Length
    if (payload[1] != 0x03) return;  // Must be EAPOL-Key
    
    // EAPOL-Key frame body fields (absolute offsets from payload start)
    // payload[4]  = Key Descriptor Type (2 = RSN/WPA2, 254 = WPA)
    // payload[5:6] = Key Information (big-endian, see bit definitions below)
    // payload[7:8] = Key Length
    // payload[9:16] = Key Replay Counter
    // payload[17:48] = Key Nonce (ANonce or SNonce)
    // payload[49:64] = Key IV
    // payload[65:72] = Key RSC
    // payload[73:80] = Reserved
    // payload[81:96] = Key MIC
    // payload[97:98] = Key Data Length
    // payload[99+]  = Key Data
    
    uint8_t descType = payload[4];
    if (descType != 0x02 && descType != 0xFE) return;  // Only WPA2 (RSN) and WPA
    
    uint16_t keyInfo = (payload[5] << 8) | payload[6];
    
    // Key Information bit fields (802.11-2020 Table 12-6 / IEEE 802.11 §12.7.2):
    // Bit 0-2: Key Descriptor Version (1=ARC4, 2=AES/HMAC-SHA1, 3=AES/AES-128-CMAC)
    // Bit 3:   Key Type (0=Group, 1=Pairwise)
    // Bit 4-5: Key Index
    // Bit 6:   Install (Key is for PTK installation)
    // Bit 7:   Key ACK (Frame requires acknowledgment / has key data)
    // Bit 8:   Key MIC (Frame carries a MIC)
    // Bit 9:   Secure (Frame is encrypted / from authenticator)
    // Bit 10:  Error (MIC failure indication)
    // Bit 11:  Request (Station requests 4-way handshake)
    // Bit 12:  Encrypted Key Data
    // Bit 13:  SMK Message
    
    bool isPairwise = (keyInfo & 0x0008) != 0;  // Bit 3
    bool install    = (keyInfo & 0x0040) != 0;  // Bit 6
    bool keyAck     = (keyInfo & 0x0080) != 0;  // Bit 7
    bool hasKeyMic  = (keyInfo & 0x0100) != 0;  // Bit 8
    bool secure     = (keyInfo & 0x0200) != 0;  // Bit 9
    
    // 4-way handshake message identification (WPA2 RSN):
    // Message 1 (AP→STA): keyAck=1, keyMic=0, install=0, keyDataLen>0
    // Message 2 (STA→AP): keyMic=1, secure=0, keyDataLen>0  
    // Message 3 (AP→STA): keyMic=1, secure=1, keyAck=1, install=1, keyDataLen>0
    // Message 4 (STA→AP): keyMic=1, secure=0, keyDataLen==0
    
    uint16_t keyDataLen = (payload[97] << 8) | payload[98];
    if (keyDataLen > (uint16_t)(len - 99)) {
        keyDataLen = 0;  // Safety clamp
    }
    
    // Resolve SSID
    char targetSSID[33] = {0};
    if (ssid && strlen(ssid) > 0) {
        strncpy(targetSSID, ssid, 32);
    } else {
        auto& db = getNetworkDatabase();
        for (const auto& net : db.getNetworks()) {
            if (memcmp(net.bssid, bssid, 6) == 0) {
                strncpy(targetSSID, net.ssid, 32);
                break;
            }
        }
    }
    
    // Create pending handshake entry
    PendingHandshake hs = {};
    memcpy(hs.bssid, bssid, 6);
    memcpy(hs.clientMac, isPairwise ? (secure ? dstMac : srcMac) : srcMac, 6);
    strncpy(hs.ssid, targetSSID, 32);
    hs.lastSeen = GetHAL().millis();
    hs.hasM1 = false;
    hs.hasM2 = false;
    hs.hasM3 = false;
    hs.hasM4 = false;
    
    // Detect message type
    if (keyAck && !hasKeyMic && !install && keyDataLen > 0) {
        // Message 1: AP sends ANonce
        hs.hasM1 = true;
        if (len >= 49) {
            memcpy(hs.anonce, &payload[17], 32);
        }
        ESP_LOGD(TAG, "M1: ANonce from %s", targetSSID[0] ? targetSSID : "unknown");
    }
    else if (hasKeyMic && !secure && keyDataLen > 0) {
        // Message 2: Client sends SNonce + MIC
        hs.hasM2 = true;
        if (len >= 49) {
            memcpy(hs.snonce, &payload[17], 32);
        }
        if (len >= 97) {
            memcpy(hs.mic, &payload[81], 16);
        }
        ESP_LOGD(TAG, "M2: SNonce+MIC from %s", targetSSID[0] ? targetSSID : "unknown");
    }
    else if (hasKeyMic && secure && keyAck && install && keyDataLen > 0) {
        // Message 3: AP sends GTK + MIC
        hs.hasM3 = true;
        ESP_LOGD(TAG, "M3: GTK+MIC for %s", targetSSID[0] ? targetSSID : "unknown");
    }
    else if (hasKeyMic && !secure && keyDataLen == 0) {
        // Message 4: Client ACK
        hs.hasM4 = true;
        ESP_LOGD(TAG, "M4: ACK for %s", targetSSID[0] ? targetSSID : "unknown");
    }
    else {
        // Unknown or retransmitted frame
        return;
    }
    
    // Find or create pending handshake
    int idx = findPendingHandshake(bssid, hs.clientMac);
    if (idx >= 0) {
        // Merge new message flags with existing entry
        if (hs.hasM1) _pendingHandshakes[idx].hasM1 = true;
        if (hs.hasM2) _pendingHandshakes[idx].hasM2 = true;
        if (hs.hasM3) _pendingHandshakes[idx].hasM3 = true;
        if (hs.hasM4) _pendingHandshakes[idx].hasM4 = true;
        _pendingHandshakes[idx].lastSeen = GetHAL().millis();
    } else if (_pendingHandshakes.size() < MAX_PENDING) {
        _pendingHandshakes.push_back(hs);
        idx = _pendingHandshakes.size() - 1;
    } else {
        ESP_LOGW(TAG, "Max pending handshakes reached, dropping frame");
        return;
    }
    
    // Check for complete handshake (M1+M2 or M1+M2+M3 or full M1+M2+M3+M4)
    if (idx >= 0) {
        auto& phs = _pendingHandshakes[idx];
        if (phs.hasM1 && (phs.hasM2 || phs.hasM3)) {
            ESP_LOGI(TAG, "Handshake captured for %s: M1=%d M2=%d M3=%d M4=%d [BSSID %02X:%02X:%02X:%02X:%02X:%02X]",
                     phs.ssid, phs.hasM1, phs.hasM2, phs.hasM3, phs.hasM4,
                     phs.bssid[0], phs.bssid[1], phs.bssid[2], phs.bssid[3], phs.bssid[4], phs.bssid[5]);
            getNetworkDatabase().markNetworkHasCapture(bssid);
            completeHandshake(idx);
        }
    }
}

static HandshakeParser _handshakeParser;

HandshakeParser& getHandshakeParser() {
    return _handshakeParser;
}

}
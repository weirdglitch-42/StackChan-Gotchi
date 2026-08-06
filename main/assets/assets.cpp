/*
 * SPDX-FileCopyrightText: 2026 StackChan-Gotchi
 * SPDX-License-Identifier: MIT
 *
 * Embedded-image lookup for assets::get_image(). The .bin files are
 * pre-converted LVGL images (lv_image_header_t + RGB565 payload) embedded
 * via EMBED_FILES in CMakeLists.txt.
 */
#include "assets.h"
#include <mooncake_log.h>
#include <cstring>
#include <map>
#include <string>

#define EMBED_DECLARE(name)                                                            \
    extern const char _binary_##name##_start[] asm("_binary_" #name "_start");         \
    extern const char _binary_##name##_end[] asm("_binary_" #name "_end")

EMBED_DECLARE(icon_bat_lightning_bin);
EMBED_DECLARE(icon_home_bin);
EMBED_DECLARE(icon_wifi_high_bin);
EMBED_DECLARE(icon_wifi_low_bin);
EMBED_DECLARE(icon_wifi_medium_bin);
EMBED_DECLARE(icon_wifi_slash_bin);

namespace assets {

struct EmbeddedAsset {
    const char* start;
    const char* end;
};

static const std::map<std::string, EmbeddedAsset>& asset_map()
{
    static const std::map<std::string, EmbeddedAsset> map = {
        {"icon_bat_lightning.bin", {_binary_icon_bat_lightning_bin_start, _binary_icon_bat_lightning_bin_end}},
        {"icon_home.bin", {_binary_icon_home_bin_start, _binary_icon_home_bin_end}},
        {"icon_wifi_high.bin", {_binary_icon_wifi_high_bin_start, _binary_icon_wifi_high_bin_end}},
        {"icon_wifi_low.bin", {_binary_icon_wifi_low_bin_start, _binary_icon_wifi_low_bin_end}},
        {"icon_wifi_medium.bin", {_binary_icon_wifi_medium_bin_start, _binary_icon_wifi_medium_bin_end}},
        {"icon_wifi_slash.bin", {_binary_icon_wifi_slash_bin_start, _binary_icon_wifi_slash_bin_end}},
    };
    return map;
}

lv_image_dsc_t get_image(std::string_view name)
{
    std::string key(name);
    lv_image_dsc_t dsc = {0};

    auto it = asset_map().find(key);
    if (it == asset_map().end()) {
        mclog::tagError("Assets", "get image asset {} failed: not found", name);
        return dsc;
    }

    const auto& asset = it->second;
    const size_t data_size = static_cast<size_t>(asset.end - asset.start);

    // .bin assets carry a 4-byte lv_image_header_t followed by pixel data
    if (data_size > sizeof(lv_image_header_t)) {
        memcpy(&dsc.header, asset.start, sizeof(lv_image_header_t));
        dsc.data_size = data_size - sizeof(lv_image_header_t);
        dsc.data      = reinterpret_cast<const uint8_t*>(asset.start) + sizeof(lv_image_header_t);
    } else {
        mclog::tagError("Assets", "bin asset {} size too small", name);
    }

    return dsc;
}

}  // namespace assets

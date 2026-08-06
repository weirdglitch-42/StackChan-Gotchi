/*
 * SPDX-FileCopyrightText: 2026 StackChan-Gotchi
 * SPDX-License-Identifier: MIT
 *
 * Minimal assets API for the standalone gotchi firmware.
 * Images are embedded in the firmware binary (EMBED_FILES), no SPIFFS
 * assets partition required.
 */
#pragma once
#include <lvgl.h>
#include <string_view>

namespace assets {

lv_image_dsc_t get_image(std::string_view name);

}  // namespace assets

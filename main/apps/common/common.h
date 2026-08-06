/*
 * SPDX-FileCopyrightText: 2026 StackChan-Gotchi
 * SPDX-License-Identifier: MIT
 */
#pragma once
#include "home_indicator/home_indicator.h"
#include "loading_page/loading_page.h"
#include "status_bar/status_bar.h"
#include <string_view>

namespace common {

inline constexpr std::string_view FirmwareVersion = "V" FIRMWARE_VERSION;

}

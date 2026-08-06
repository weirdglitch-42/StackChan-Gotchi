/*
 * SPDX-FileCopyrightText: 2026 StackChan-Gotchi
 * SPDX-License-Identifier: MIT
 */
#include "hal_bridge.h"
#include <mutex>

namespace hal_bridge {

/* -------------------------------------------------------------------------- */
/*                            State and touch point                           */
/* -------------------------------------------------------------------------- */

static std::mutex _mutex;
static Data_t _data;

void lock()
{
    _mutex.lock();
}

void unlock()
{
    _mutex.unlock();
}

Data_t& get_data()
{
    return _data;
}

void set_touch_point(int num, int x, int y)
{
    std::lock_guard<std::mutex> lock(_mutex);
    _data.touchPoint.num = num;
    _data.touchPoint.x   = x;
    _data.touchPoint.y   = y;
}

TouchPoint_t get_touch_point()
{
    std::lock_guard<std::mutex> lock(_mutex);
    return _data.touchPoint;
}

/* -------------------------------------------------------------------------- */
/*                                   Display                                  */
/* -------------------------------------------------------------------------- */

lv_disp_t* display_get_lvgl_display()
{
    return StackChanAvatarDisplay::instance()->GetLvglDisplay();
}

void disply_lvgl_lock()
{
    StackChanAvatarDisplay::instance()->LvglLock();
}

void disply_lvgl_unlock()
{
    StackChanAvatarDisplay::instance()->LvglUnlock();
}

void app_play_tone(int frequency, int duration_ms)
{
    // Tone generation - stub for now (no audio hardware in standalone gotchi)
    (void)frequency;
    (void)duration_ms;
}

}  // namespace hal_bridge

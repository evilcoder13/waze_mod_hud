#pragma once

#include <cstdint>
#include <freertos/FreeRTOS.h>
#include <freertos/semphr.h>

class DisplayDriver {
public:
    static bool init(SemaphoreHandle_t lvgl_mutex);
    static void setBrightness(uint8_t percent);
    // Safe to call from any context holding or not holding s_lvgl_mutex.
    // The flip itself is performed by the render task outside the LVGL lock.
    static void requestMirrorToggle();
    static bool isMirrored();
    static void startRenderTask();
};

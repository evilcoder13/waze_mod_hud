#pragma once

#include <lvgl.h>
#include "hlp/hlp_state.h"

enum class ScreenState {
    BOOT,
    CONNECTING,
    HUD_ACTIVE,
    NO_SIGNAL
};

// Layout for the 320x240 landscape panel (DISPLAY_ROTATION=1).
// docs/DISPLAY_LAYOUT.md is written in a 240x320 portrait frame; the
// turn icon position/size (132,40 / 96x96) is kept as specified, the rest
// of the zones are re-flowed for landscape. See the report for details.
constexpr int ZONE_ALERT_X = 0,    ZONE_ALERT_Y = 0;
constexpr int ZONE_ALERT_W = 320,  ZONE_ALERT_H = 30;

constexpr int ZONE_SPEED_X = 0,    ZONE_SPEED_Y = 30;
constexpr int ZONE_SPEED_W = 120,  ZONE_SPEED_H = 156;

constexpr int ZONE_TURN_X  = 124,  ZONE_TURN_Y  = 30;
constexpr int ZONE_TURN_W  = 196,  ZONE_TURN_H  = 156;

constexpr int ICON_TURN_X  = 132,  ICON_TURN_Y  = 40;
constexpr int ICON_TURN_W  = 96,   ICON_TURN_H  = 96;

constexpr int ICON_ALERT_W = 38,   ICON_ALERT_H = 38;

constexpr int ZONE_FOOTER_X = 0,   ZONE_FOOTER_Y = 188;
constexpr int ZONE_FOOTER_W = 320, ZONE_FOOTER_H = 52;

// Colors (docs/DISPLAY_LAYOUT.md, night palette)
constexpr uint32_t COLOR_BG          = 0x1A1A2E;
constexpr uint32_t COLOR_BAR         = 0x11111B;
constexpr uint32_t COLOR_FOOTER      = 0x0B0B12;
constexpr uint32_t COLOR_SPEED_NORMAL = 0xFFFFFF;
constexpr uint32_t COLOR_SPEED_OVER   = 0xFF4444;
constexpr uint32_t COLOR_TURN_ARROW   = 0x4FC3F7;
constexpr uint32_t COLOR_STREET       = 0xE0E0E0;
constexpr uint32_t COLOR_LABEL        = 0x9E9E9E;
constexpr uint32_t COLOR_SEPARATOR    = 0x424242;
constexpr uint32_t COLOR_AVG_TEXT     = 0xFF5722;

class HudScreen {
public:
    static void init();
    static void setScreenState(ScreenState state);
    static void updateData(const HudState& state);

private:
    static void createBootScreen();
    static void createConnectingScreen();
    static void createHudScreen();
    static void createNoSignalScreen();
};

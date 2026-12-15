#include "hud_screen.h"
#include "turn_icons.h"
#include "fonts/fonts.h"
#include "config.h"
#include "utils/logger.h"
#include <cstdio>
#include <cstring>

static lv_obj_t* s_scr_boot = nullptr;
static lv_obj_t* s_scr_connecting = nullptr;
static lv_obj_t* s_scr_hud = nullptr;
static lv_obj_t* s_scr_no_signal = nullptr;

// Canvas buffers: ARGB/alpha format so the background stays transparent
static uint8_t s_turn_cbuf[LV_CANVAS_BUF_SIZE_TRUE_COLOR_ALPHA(TURN_ICON_PX, TURN_ICON_PX)];
static uint8_t s_alert_cbuf[LV_CANVAS_BUF_SIZE_TRUE_COLOR_ALPHA(ALERT_ICON_PX, ALERT_ICON_PX)];

// 1. Top bar
static lv_obj_t* s_bar_top = nullptr;
static lv_obj_t* s_lbl_top_alert = nullptr;

// 2. Left: speed, limit, clock
static lv_obj_t* s_lbl_speed = nullptr;
static lv_obj_t* s_lbl_speed_unit = nullptr;
static lv_obj_t* s_obj_limit_circle = nullptr;
static lv_obj_t* s_lbl_limit = nullptr;
static lv_obj_t* s_lbl_clock = nullptr;

// 3. Right: turn icon, distance, next street
static lv_obj_t* s_canvas_turn = nullptr;
static lv_obj_t* s_lbl_turn_dst = nullptr;
static lv_obj_t* s_lbl_turn_st2 = nullptr;

// 4. Far right: primary alert card and two secondary signs
static lv_obj_t* s_obj_alert_main = nullptr;
static lv_obj_t* s_canvas_alert = nullptr;
static lv_obj_t* s_lbl_alert_dst = nullptr;

static lv_obj_t* s_obj_sub_alr[2] = {nullptr, nullptr};
static lv_obj_t* s_lbl_sub_alr_val[2] = {nullptr, nullptr};
static lv_obj_t* s_lbl_sub_alr_dst[2] = {nullptr, nullptr};

// 5. Footer: street (left/top), ETA or avg-zone text (bottom)
static lv_obj_t* s_bar_footer = nullptr;
static lv_obj_t* s_lbl_street = nullptr;
static lv_obj_t* s_lbl_eta_info = nullptr;

// ------------------------------------------------------------------
// Update helpers: only touch LVGL when the value actually differs.
// The widget itself is the "last value" cache (text / color / flag).
// ------------------------------------------------------------------
static void set_label_text(lv_obj_t* lbl, const char* txt) {
    if (strcmp(lv_label_get_text(lbl), txt) != 0) {
        lv_label_set_text(lbl, txt);
    }
}

static void set_text_color(lv_obj_t* obj, uint32_t hex) {
    lv_color_t c = lv_color_hex(hex);
    if (!lv_color_eq(lv_obj_get_style_text_color(obj, 0), c)) {
        lv_obj_set_style_text_color(obj, c, 0);
    }
}

static void set_bg_color(lv_obj_t* obj, uint32_t hex) {
    lv_color_t c = lv_color_hex(hex);
    if (!lv_color_eq(lv_obj_get_style_bg_color(obj, 0), c)) {
        lv_obj_set_style_bg_color(obj, c, 0);
    }
}

static void set_hidden(lv_obj_t* obj, bool hidden) {
    bool cur = lv_obj_has_flag(obj, LV_OBJ_FLAG_HIDDEN);
    if (cur != hidden) {
        if (hidden) lv_obj_add_flag(obj, LV_OBJ_FLAG_HIDDEN);
        else        lv_obj_clear_flag(obj, LV_OBJ_FLAG_HIDDEN);
    }
}

// Canvas used as a picture: transparent, no border, no padding
static lv_obj_t* make_canvas(lv_obj_t* parent, void* buf, int w, int h) {
    lv_obj_t* c = lv_canvas_create(parent);
    lv_canvas_set_buffer(c, buf, w, h, LV_IMG_CF_TRUE_COLOR_ALPHA);
    lv_canvas_fill_bg(c, lv_color_hex(0x000000), LV_OPA_TRANSP);
    lv_obj_set_style_bg_opa(c, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(c, 0, 0);
    lv_obj_set_style_pad_all(c, 0, 0);
    lv_obj_clear_flag(c, LV_OBJ_FLAG_SCROLLABLE);
    return c;
}

static lv_obj_t* make_label(lv_obj_t* parent, const lv_font_t* font, uint32_t color, int x, int y) {
    lv_obj_t* l = lv_label_create(parent);
    lv_label_set_text(l, "");
    lv_obj_set_style_text_font(l, font, 0);
    lv_obj_set_style_text_color(l, lv_color_hex(color), 0);
    lv_obj_set_pos(l, x, y);
    return l;
}

// Top bar colors by alert severity (docs/DISPLAY_LAYOUT.md)
static void alert_bar_colors(int alr, uint32_t& bg, uint32_t& fg) {
    switch (alr) {
        case 1: case 2: case 3: case 46:
            bg = 0xF44336; fg = 0xFFFFFF; break;   // police / camera: red
        case 6:
            bg = 0xFFC107; fg = 0x000000; break;   // traffic: yellow
        default:
            bg = 0xFF9800; fg = 0x000000; break;   // hazard / accident / other: orange
    }
}

// ------------------------------------------------------------------
// Screens
// ------------------------------------------------------------------
void HudScreen::createBootScreen() {
    s_scr_boot = lv_obj_create(nullptr);
    lv_obj_set_style_bg_color(s_scr_boot, lv_color_hex(COLOR_BG), 0);

    lv_obj_t* lbl = make_label(s_scr_boot, &font_vietnam_24, 0x4FC3F7, 0, 0);
    lv_label_set_text(lbl, "WazeHUD CYD");
    lv_obj_align(lbl, LV_ALIGN_CENTER, 0, -25);

    lv_obj_t* sub = make_label(s_scr_boot, &font_vietnam_16, COLOR_LABEL, 0, 0);
    lv_label_set_text(sub, "Đang khởi động...");
    lv_obj_align(sub, LV_ALIGN_CENTER, 0, 20);
}

void HudScreen::createConnectingScreen() {
    s_scr_connecting = lv_obj_create(nullptr);
    lv_obj_set_style_bg_color(s_scr_connecting, lv_color_hex(COLOR_BG), 0);

    lv_obj_t* icon = make_label(s_scr_connecting, &lv_font_montserrat_48, 0x2196F3, 0, 0);
    lv_label_set_text(icon, LV_SYMBOL_BLUETOOTH);
    lv_obj_align(icon, LV_ALIGN_CENTER, 0, -45);

    lv_obj_t* lbl = make_label(s_scr_connecting, &font_vietnam_24, 0xFFFFFF, 0, 0);
    lv_label_set_text(lbl, "Đang tìm Waze Mod...");
    lv_obj_align(lbl, LV_ALIGN_CENTER, 0, 15);

    lv_obj_t* dev = make_label(s_scr_connecting, &font_vietnam_16, COLOR_LABEL, 0, 0);
    lv_label_set_text(dev, "Bluetooth: WazeHUD");
    lv_obj_align(dev, LV_ALIGN_CENTER, 0, 48);
}

void HudScreen::createNoSignalScreen() {
    s_scr_no_signal = lv_obj_create(nullptr);
    lv_obj_set_style_bg_color(s_scr_no_signal, lv_color_hex(COLOR_BG), 0);

    lv_obj_t* lbl = make_label(s_scr_no_signal, &font_vietnam_24, 0xFF5252, 0, 0);
    lv_label_set_text(lbl, "MẤT TÍN HIỆU");
    lv_obj_align(lbl, LV_ALIGN_CENTER, 0, -20);

    lv_obj_t* sub = make_label(s_scr_no_signal, &font_vietnam_16, 0xB0BEC5, 0, 0);
    lv_label_set_text(sub, "Mở Waze và bật dẫn đường trên điện thoại");
    lv_obj_align(sub, LV_ALIGN_CENTER, 0, 20);
}

void HudScreen::createHudScreen() {
    s_scr_hud = lv_obj_create(nullptr);
    lv_obj_set_style_bg_color(s_scr_hud, lv_color_hex(COLOR_BG), 0);
    lv_obj_set_style_pad_all(s_scr_hud, 0, 0);
    lv_obj_clear_flag(s_scr_hud, LV_OBJ_FLAG_SCROLLABLE);

    // 1. Top bar (full width). Touch anywhere flips the screen, so no button here.
    s_bar_top = lv_obj_create(s_scr_hud);
    lv_obj_set_size(s_bar_top, ZONE_ALERT_W, ZONE_ALERT_H);
    lv_obj_set_pos(s_bar_top, ZONE_ALERT_X, ZONE_ALERT_Y);
    lv_obj_set_style_radius(s_bar_top, 0, 0);
    lv_obj_set_style_border_width(s_bar_top, 0, 0);
    lv_obj_set_style_pad_all(s_bar_top, 0, 0);
    lv_obj_set_style_bg_color(s_bar_top, lv_color_hex(COLOR_BAR), 0);
    lv_obj_clear_flag(s_bar_top, LV_OBJ_FLAG_SCROLLABLE);

    s_lbl_top_alert = lv_label_create(s_bar_top);
    lv_label_set_text(s_lbl_top_alert, "WazeHUD Connected");
    lv_obj_set_width(s_lbl_top_alert, ZONE_ALERT_W - 16);
    lv_label_set_long_mode(s_lbl_top_alert, LV_LABEL_LONG_DOT);
    lv_obj_set_style_text_font(s_lbl_top_alert, &font_vietnam_16, 0);
    lv_obj_set_style_text_color(s_lbl_top_alert, lv_color_hex(0xB0BEC5), 0);
    lv_obj_align(s_lbl_top_alert, LV_ALIGN_LEFT_MID, 8, 0);

    // 2. Left column: speed, unit, limit sign, clock
    s_lbl_speed = make_label(s_scr_hud, &lv_font_montserrat_48, COLOR_SPEED_NORMAL, 8, 34);
    lv_label_set_text(s_lbl_speed, "0");

    s_lbl_speed_unit = make_label(s_scr_hud, &font_vietnam_16, COLOR_LABEL, 12, 88);
    lv_label_set_text(s_lbl_speed_unit, "km/h");

    // Vietnam speed-limit sign: white disc, red ring, black number
    s_obj_limit_circle = lv_obj_create(s_scr_hud);
    lv_obj_set_size(s_obj_limit_circle, 52, 52);
    lv_obj_set_pos(s_obj_limit_circle, 8, 116);
    lv_obj_set_style_radius(s_obj_limit_circle, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_bg_color(s_obj_limit_circle, lv_color_hex(0xFFFFFF), 0);
    lv_obj_set_style_border_color(s_obj_limit_circle, lv_color_hex(0xE53935), 0);
    lv_obj_set_style_border_width(s_obj_limit_circle, 5, 0);
    lv_obj_set_style_pad_all(s_obj_limit_circle, 0, 0);
    lv_obj_clear_flag(s_obj_limit_circle, LV_OBJ_FLAG_SCROLLABLE);

    s_lbl_limit = lv_label_create(s_obj_limit_circle);
    lv_label_set_text(s_lbl_limit, "60");
    lv_obj_set_style_text_font(s_lbl_limit, &font_vietnam_24, 0);
    lv_obj_set_style_text_color(s_lbl_limit, lv_color_hex(0x000000), 0);
    lv_obj_align(s_lbl_limit, LV_ALIGN_CENTER, 0, 0);

    s_lbl_clock = make_label(s_scr_hud, &font_vietnam_16, 0x80D8FF, 70, 140);
    lv_label_set_text(s_lbl_clock, "");

    // Separator between left and right columns
    lv_obj_t* sep = lv_obj_create(s_scr_hud);
    lv_obj_set_size(sep, 1, 150);
    lv_obj_set_pos(sep, 119, 34);
    lv_obj_set_style_radius(sep, 0, 0);
    lv_obj_set_style_border_width(sep, 0, 0);
    lv_obj_set_style_bg_color(sep, lv_color_hex(COLOR_SEPARATOR), 0);
    lv_obj_clear_flag(sep, LV_OBJ_FLAG_SCROLLABLE);

    // 3. Right column: turn icon (96x96 at 132,40), distance, next street
    s_canvas_turn = make_canvas(s_scr_hud, s_turn_cbuf, TURN_ICON_PX, TURN_ICON_PX);
    lv_obj_set_pos(s_canvas_turn, ICON_TURN_X, ICON_TURN_Y);
    lv_obj_add_flag(s_canvas_turn, LV_OBJ_FLAG_HIDDEN);

    s_lbl_turn_dst = make_label(s_scr_hud, &font_vietnam_24, 0xFFEB3B, ICON_TURN_X, 140);
    lv_label_set_text(s_lbl_turn_dst, "");

    s_lbl_turn_st2 = make_label(s_scr_hud, &font_vietnam_16, 0xB0BEC5, ICON_TURN_X, 170);
    lv_obj_set_width(s_lbl_turn_st2, 184);
    lv_label_set_long_mode(s_lbl_turn_st2, LV_LABEL_LONG_DOT);
    lv_label_set_text(s_lbl_turn_st2, "");

    // 4. Far right: primary alert card (icon + distance)
    s_obj_alert_main = lv_obj_create(s_scr_hud);
    lv_obj_set_size(s_obj_alert_main, 76, 72);
    lv_obj_set_pos(s_obj_alert_main, 240, 34);
    lv_obj_set_style_radius(s_obj_alert_main, 6, 0);
    lv_obj_set_style_bg_color(s_obj_alert_main, lv_color_hex(0x262638), 0);
    lv_obj_set_style_border_width(s_obj_alert_main, 1, 0);
    lv_obj_set_style_border_color(s_obj_alert_main, lv_color_hex(0x4FC3F7), 0);
    lv_obj_set_style_pad_all(s_obj_alert_main, 0, 0);
    lv_obj_clear_flag(s_obj_alert_main, LV_OBJ_FLAG_SCROLLABLE);

    s_canvas_alert = make_canvas(s_obj_alert_main, s_alert_cbuf, ALERT_ICON_PX, ALERT_ICON_PX);
    lv_obj_align(s_canvas_alert, LV_ALIGN_TOP_MID, 0, 4);

    s_lbl_alert_dst = lv_label_create(s_obj_alert_main);
    lv_label_set_text(s_lbl_alert_dst, "");
    lv_obj_set_style_text_font(s_lbl_alert_dst, &font_vietnam_16, 0);
    lv_obj_set_style_text_color(s_lbl_alert_dst, lv_color_hex(0xFFEB3B), 0);
    lv_obj_align(s_lbl_alert_dst, LV_ALIGN_TOP_MID, 0, 46);

    lv_obj_add_flag(s_obj_alert_main, LV_OBJ_FLAG_HIDDEN);

    // Secondary upcoming signs (alrs[0], alrs[1])
    for (int i = 0; i < 2; i++) {
        int x = 240 + i * 38;
        s_obj_sub_alr[i] = lv_obj_create(s_scr_hud);
        lv_obj_set_size(s_obj_sub_alr[i], 30, 30);
        lv_obj_set_pos(s_obj_sub_alr[i], x + 4, 114);
        lv_obj_set_style_radius(s_obj_sub_alr[i], LV_RADIUS_CIRCLE, 0);
        lv_obj_set_style_bg_color(s_obj_sub_alr[i], lv_color_hex(0xFFFFFF), 0);
        lv_obj_set_style_border_color(s_obj_sub_alr[i], lv_color_hex(0xE53935), 0);
        lv_obj_set_style_border_width(s_obj_sub_alr[i], 3, 0);
        lv_obj_set_style_pad_all(s_obj_sub_alr[i], 0, 0);
        lv_obj_clear_flag(s_obj_sub_alr[i], LV_OBJ_FLAG_SCROLLABLE);

        s_lbl_sub_alr_val[i] = lv_label_create(s_obj_sub_alr[i]);
        lv_label_set_text(s_lbl_sub_alr_val[i], "");
        lv_obj_set_style_text_font(s_lbl_sub_alr_val[i], &font_vietnam_16, 0);
        lv_obj_set_style_text_color(s_lbl_sub_alr_val[i], lv_color_hex(0x000000), 0);
        lv_obj_align(s_lbl_sub_alr_val[i], LV_ALIGN_CENTER, 0, 0);

        s_lbl_sub_alr_dst[i] = make_label(s_scr_hud, &font_vietnam_16, 0x4FC3F7, x, 148);
        lv_label_set_text(s_lbl_sub_alr_dst[i], "");

        lv_obj_add_flag(s_obj_sub_alr[i], LV_OBJ_FLAG_HIDDEN);
        lv_obj_add_flag(s_lbl_sub_alr_dst[i], LV_OBJ_FLAG_HIDDEN);
    }

    // 5. Footer: street (top line, 24px) and ETA / avg-zone text (bottom line)
    s_bar_footer = lv_obj_create(s_scr_hud);
    lv_obj_set_size(s_bar_footer, ZONE_FOOTER_W, ZONE_FOOTER_H);
    lv_obj_set_pos(s_bar_footer, ZONE_FOOTER_X, ZONE_FOOTER_Y);
    lv_obj_set_style_radius(s_bar_footer, 0, 0);
    lv_obj_set_style_border_width(s_bar_footer, 0, 0);
    lv_obj_set_style_pad_all(s_bar_footer, 0, 0);
    lv_obj_set_style_bg_color(s_bar_footer, lv_color_hex(COLOR_FOOTER), 0);
    lv_obj_clear_flag(s_bar_footer, LV_OBJ_FLAG_SCROLLABLE);

    s_lbl_street = lv_label_create(s_bar_footer);
    lv_label_set_text(s_lbl_street, "");
    lv_obj_set_width(s_lbl_street, ZONE_FOOTER_W - 16);
    lv_label_set_long_mode(s_lbl_street, LV_LABEL_LONG_DOT);
    lv_obj_set_style_text_font(s_lbl_street, &font_vietnam_24, 0);
    lv_obj_set_style_text_color(s_lbl_street, lv_color_hex(COLOR_STREET), 0);
    lv_obj_set_pos(s_lbl_street, 8, 1);

    s_lbl_eta_info = lv_label_create(s_bar_footer);
    lv_label_set_text(s_lbl_eta_info, "");
    lv_obj_set_width(s_lbl_eta_info, ZONE_FOOTER_W - 16);
    lv_label_set_long_mode(s_lbl_eta_info, LV_LABEL_LONG_DOT);
    lv_obj_set_style_text_align(s_lbl_eta_info, LV_TEXT_ALIGN_RIGHT, 0);
    lv_obj_set_style_text_font(s_lbl_eta_info, &font_vietnam_16, 0);
    lv_obj_set_style_text_color(s_lbl_eta_info, lv_color_hex(0xCFD8DC), 0);
    lv_obj_set_pos(s_lbl_eta_info, 8, 32);
}

void HudScreen::init() {
    createBootScreen();
    createConnectingScreen();
    createHudScreen();
    createNoSignalScreen();
    setScreenState(ScreenState::BOOT);
}

void HudScreen::setScreenState(ScreenState state) {
    switch (state) {
        case ScreenState::BOOT:
            lv_scr_load(s_scr_boot);
            break;
        case ScreenState::CONNECTING:
            lv_scr_load(s_scr_connecting);
            break;
        case ScreenState::HUD_ACTIVE:
            lv_scr_load(s_scr_hud);
            break;
        case ScreenState::NO_SIGNAL:
            lv_scr_load(s_scr_no_signal);
            break;
    }
}

static void format_distance(char* out, size_t n, int metres) {
    if (metres >= 1000) snprintf(out, n, "%.1f KM", metres / 1000.0f);
    else                snprintf(out, n, "%d M", metres);
}

template <typename AlertT>
static void update_sub_alert(int idx, const AlertT* alerts, int count) {
    char buf[16];
    bool present = idx < count && alerts[idx].v > 0;
    if (present) {
        snprintf(buf, sizeof(buf), "%d", alerts[idx].v);
        set_label_text(s_lbl_sub_alr_val[idx], buf);
        if (alerts[idx].d >= 1000) snprintf(buf, sizeof(buf), "%.1fK", alerts[idx].d / 1000.0f);
        else                       snprintf(buf, sizeof(buf), "%dM", alerts[idx].d);
        set_label_text(s_lbl_sub_alr_dst[idx], buf);
    }
    set_hidden(s_obj_sub_alr[idx], !present);
    set_hidden(s_lbl_sub_alr_dst[idx], !present);
}

void HudScreen::updateData(const HudState& state) {
    char buf[64];

    // ---- 1. Top bar ----
    if (state.alr > 0) {
        if (state.alrD >= 0) snprintf(buf, sizeof(buf), "%s (%d m)", get_alert_name_vi(state.alr), state.alrD);
        else                 snprintf(buf, sizeof(buf), "%s", get_alert_name_vi(state.alr));
        uint32_t bg, fg;
        alert_bar_colors(state.alr, bg, fg);
        set_label_text(s_lbl_top_alert, buf);
        set_bg_color(s_bar_top, bg);
        set_text_color(s_lbl_top_alert, fg);
    } else {
        set_label_text(s_lbl_top_alert, "WazeHUD • Connected");
        set_bg_color(s_bar_top, COLOR_BAR);
        set_text_color(s_lbl_top_alert, 0xB0BEC5);
    }

    // ---- 2. Speed, limit, clock (left) ----
    snprintf(buf, sizeof(buf), "%d", state.spd);
    set_label_text(s_lbl_speed, buf);
    bool over = state.over || (state.lim > 0 && state.spd > state.lim);
    set_text_color(s_lbl_speed, over ? COLOR_SPEED_OVER : COLOR_SPEED_NORMAL);

    // Keep showing the last valid limit when the feed reports 0
    static int s_last_valid_limit = 60;
    if (state.lim > 0) s_last_valid_limit = state.lim;
    snprintf(buf, sizeof(buf), "%d", s_last_valid_limit);
    set_label_text(s_lbl_limit, buf);

    if (strlen(state.eta) > 0 && state.rmin > 0) {
        int eh = 0, em = 0;
        if (sscanf(state.eta, "%d:%d", &eh, &em) == 2) {
            int cur_total_m = (eh * 60 + em - state.rmin + 1440) % 1440;
            snprintf(buf, sizeof(buf), "%02d:%02d", cur_total_m / 60, cur_total_m % 60);
            set_label_text(s_lbl_clock, buf);
        } else {
            set_label_text(s_lbl_clock, "");
        }
    } else {
        set_label_text(s_lbl_clock, "");
    }

    // ---- 3. Turn (right) ----
    static int s_last_drawn_trn = -1;
    if (state.nav && state.trn > 0) {
        if (s_last_drawn_trn != state.trn) {
            draw_turn_arrow_canvas(s_canvas_turn, state.trn, lv_color_hex(COLOR_TURN_ARROW));
            s_last_drawn_trn = state.trn;
        }
        set_hidden(s_canvas_turn, false);
        if (state.dst >= 0) {
            format_distance(buf, sizeof(buf), state.dst);
            set_label_text(s_lbl_turn_dst, buf);
        } else {
            set_label_text(s_lbl_turn_dst, "");
        }
        if (strlen(state.st2) > 0) {
            snprintf(buf, sizeof(buf), "Rẽ: %s", state.st2);
            set_label_text(s_lbl_turn_st2, buf);
        } else {
            set_label_text(s_lbl_turn_st2, "");
        }
    } else {
        s_last_drawn_trn = -1;   // force redraw next time the arrow appears
        set_hidden(s_canvas_turn, true);
        set_label_text(s_lbl_turn_dst, "");
        set_label_text(s_lbl_turn_st2, "");
    }

    // ---- 4. Alerts (far right) ----
    static int s_last_drawn_alr = -1;
    if (state.alr > 0) {
        if (s_last_drawn_alr != state.alr) {
            draw_alert_icon_canvas(s_canvas_alert, state.alr);
            s_last_drawn_alr = state.alr;
        }
        if (state.alrD >= 0) {
            format_distance(buf, sizeof(buf), state.alrD);
            set_label_text(s_lbl_alert_dst, buf);
        } else {
            set_label_text(s_lbl_alert_dst, "");
        }
        set_hidden(s_obj_alert_main, false);
    } else {
        s_last_drawn_alr = -1;
        set_hidden(s_obj_alert_main, true);
    }

    update_sub_alert(0, state.alrs, state.alrs_count);
    update_sub_alert(1, state.alrs, state.alrs_count);

    // ---- 5. Footer ----
    set_label_text(s_lbl_street, state.st);

    if (state.avg) {
        if (state.avgL > 0) snprintf(buf, sizeof(buf), "CẤM VƯỢT (%dm)", state.avgL);
        else                snprintf(buf, sizeof(buf), "CẤM VƯỢT");
        set_label_text(s_lbl_eta_info, buf);
        set_text_color(s_lbl_eta_info, COLOR_AVG_TEXT);
    } else if (state.nav && (strlen(state.eta) > 0 || state.rm > 0 || state.rkm > 0)) {
        char eta_buf[20] = "";
        char dist_buf[20] = "";
        if (strlen(state.eta) > 0) snprintf(eta_buf, sizeof(eta_buf), "ETA %s", state.eta);
        if (state.rm > 0)          snprintf(dist_buf, sizeof(dist_buf), "%.1f km", state.rm / 1000.0f);
        else if (state.rkm > 0)    snprintf(dist_buf, sizeof(dist_buf), "%.1f km", state.rkm);

        if (strlen(eta_buf) > 0 && strlen(dist_buf) > 0) snprintf(buf, sizeof(buf), "%s   Còn %s", eta_buf, dist_buf);
        else if (strlen(eta_buf) > 0)                    snprintf(buf, sizeof(buf), "%s", eta_buf);
        else                                             snprintf(buf, sizeof(buf), "Còn %s", dist_buf);
        set_label_text(s_lbl_eta_info, buf);
        set_text_color(s_lbl_eta_info, 0xCFD8DC);
    } else {
        set_label_text(s_lbl_eta_info, "");
    }
}

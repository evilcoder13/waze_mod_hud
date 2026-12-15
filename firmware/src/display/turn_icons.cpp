#include "turn_icons.h"

const char* get_alert_name_vi(int alr_code) {
    switch (alr_code) {
        case 1:  return "CẢNH SÁT";
        case 2:  return "CAM TỐC ĐỘ";
        case 3:  return "CAM ĐÈN ĐỎ";
        case 4:  return "NGUY HIỂM";
        case 5:  return "TAI NẠN";
        case 6:  return "KẸT XE";
        case 7:  return "ĐƯỜNG ĐÓNG";
        case 8:  return "GIẢM TỐC";
        case 9:  return "CẤM VƯỢT";
        case 10: return "HẾT CẤM VƯỢT";
        case 11: return "ĐƯỜNG SẮT";
        case 12: return "TRẠM THU PHÍ";
        case 13: return "XE DỪNG";
        case 14: return "CÔNG TRƯỜNG";
        case 15: return "Ổ GÀ";
        case 16: return "THỜI TIẾT";
        case 18: return "NGUY HIỂM";
        case 21: return "HẾT GIỚI HẠN";
        case 56: return "GỜ GIẢM TỐC";
        case 57: return "TRƯỜNG HỌC";
        default: return "CẢNH BÁO";
    }
}

// Turn arrows are authored on a 48x48 grid and scaled 2x to the 96x96 canvas.
static inline lv_point_t tp(int x, int y) {
    lv_point_t p;
    p.x = (lv_coord_t)(x * 2);
    p.y = (lv_coord_t)(y * 2);
    return p;
}

void draw_turn_arrow_canvas(lv_obj_t* canvas, int trn_code, lv_color_t color) {
    if (!canvas) return;
    lv_canvas_fill_bg(canvas, lv_color_hex(0x000000), LV_OPA_TRANSP);

    lv_draw_line_dsc_t line_dsc;
    lv_draw_line_dsc_init(&line_dsc);
    line_dsc.color = color;
    line_dsc.width = 12;            // thick stroke for 96px icon
    line_dsc.round_start = 1;
    line_dsc.round_end = 1;

    lv_draw_rect_dsc_t tri_dsc;
    lv_draw_rect_dsc_init(&tri_dsc);
    tri_dsc.bg_color = color;
    tri_dsc.bg_opa = LV_OPA_COVER;
    tri_dsc.border_width = 0;

    // Helper: draw a polyline (n points, grid coords) then a filled head (3 points, grid coords)
    auto shaft = [&](const lv_point_t* grid, int n) {
        lv_point_t pts[5];
        for (int i = 0; i < n; i++) pts[i] = tp(grid[i].x, grid[i].y);
        lv_canvas_draw_line(canvas, pts, n, &line_dsc);
    };
    auto head = [&](const lv_point_t* grid) {
        lv_point_t pts[3];
        for (int i = 0; i < 3; i++) pts[i] = tp(grid[i].x, grid[i].y);
        lv_canvas_draw_polygon(canvas, pts, 3, &tri_dsc);
    };

    switch (trn_code) {
        case 1:
        case 19: {
            lv_point_t p[2] = { {24, 40}, {24, 16} };
            shaft(p, 2);
            lv_point_t h[3] = { {12, 22}, {24, 5}, {36, 22} };
            head(h);
            break;
        }
        case 2:
        case 6: {
            lv_point_t p[3] = { {36, 40}, {36, 24}, {16, 24} };
            shaft(p, 3);
            lv_point_t h[3] = { {20, 13}, {4, 24}, {20, 35} };
            head(h);
            break;
        }
        case 3:
        case 7: {
            lv_point_t p[3] = { {12, 40}, {12, 24}, {32, 24} };
            shaft(p, 3);
            lv_point_t h[3] = { {28, 13}, {44, 24}, {28, 35} };
            head(h);
            break;
        }
        case 4:
        case 13:
        case 15: {
            lv_point_t p[3] = { {30, 42}, {30, 27}, {15, 14} };
            shaft(p, 3);
            lv_point_t h[3] = { {24, 5}, {7, 8}, {16, 25} };
            head(h);
            break;
        }
        case 5:
        case 14:
        case 16: {
            lv_point_t p[3] = { {18, 42}, {18, 27}, {33, 14} };
            shaft(p, 3);
            lv_point_t h[3] = { {24, 5}, {41, 8}, {32, 25} };
            head(h);
            break;
        }
        case 8:
        case 9:
        case 20: {
            lv_point_t p[5] = { {34, 42}, {34, 18}, {30, 9}, {18, 9}, {14, 24} };
            shaft(p, 5);
            lv_point_t h[3] = { {5, 24}, {14, 40}, {23, 24} };
            head(h);
            break;
        }
        case 10:
        case 11:
        case 12: {
            lv_draw_arc_dsc_t arc_dsc;
            lv_draw_arc_dsc_init(&arc_dsc);
            arc_dsc.color = color;
            arc_dsc.width = 10;
            lv_canvas_draw_arc(canvas, 48, 52, 28, 45, 330, &arc_dsc);
            lv_point_t h[3] = { {34, 12}, {44, 26}, {28, 24} };
            head(h);
            break;
        }
        case 17: {
            lv_point_t pole[2] = { {14, 44}, {14, 6} };
            shaft(pole, 2);
            lv_point_t flag[3] = { {14, 6}, {42, 17}, {14, 28} };
            head(flag);
            break;
        }
        default:
            break;
    }
}

void draw_alert_icon_canvas(lv_obj_t* canvas, int alr_code) {
    if (!canvas) return;
    lv_canvas_fill_bg(canvas, lv_color_hex(0x000000), LV_OPA_TRANSP);

    lv_draw_rect_dsc_t r_dsc;
    lv_draw_rect_dsc_init(&r_dsc);

    lv_draw_line_dsc_t l_dsc;
    lv_draw_line_dsc_init(&l_dsc);

    if (alr_code == 1) { // Police
        r_dsc.bg_color = lv_color_hex(0x1976D2);
        r_dsc.bg_opa = LV_OPA_COVER;
        r_dsc.radius = 6;
        lv_canvas_draw_rect(canvas, 4, 4, 30, 30, &r_dsc);

        r_dsc.bg_color = lv_color_hex(0xFFFFFF);
        r_dsc.radius = 3;
        lv_canvas_draw_rect(canvas, 9, 15, 20, 7, &r_dsc);
    }
    else if (alr_code == 2 || alr_code == 3) { // Red light / Camera
        // Camera body (Cyan)
        r_dsc.bg_color = lv_color_hex(0x00E5FF);
        r_dsc.bg_opa = LV_OPA_COVER;
        r_dsc.radius = 4;
        lv_canvas_draw_rect(canvas, 3, 8, 22, 22, &r_dsc);

        // Flash notch
        r_dsc.bg_color = lv_color_hex(0x00B0FF);
        r_dsc.radius = 1;
        lv_canvas_draw_rect(canvas, 6, 4, 7, 4, &r_dsc);

        // Lens
        r_dsc.bg_color = lv_color_hex(0x111118);
        r_dsc.radius = LV_RADIUS_CIRCLE;
        lv_canvas_draw_rect(canvas, 9, 14, 10, 10, &r_dsc);

        // Traffic light pole (right)
        r_dsc.bg_color = lv_color_hex(0x212121);
        r_dsc.radius = 3;
        lv_canvas_draw_rect(canvas, 28, 4, 7, 28, &r_dsc);

        // Red light on top
        r_dsc.bg_color = lv_color_hex(0xFF1744);
        r_dsc.radius = LV_RADIUS_CIRCLE;
        lv_canvas_draw_rect(canvas, 29, 5, 5, 5, &r_dsc);

        // Yellow light
        r_dsc.bg_color = (alr_code == 3) ? lv_color_hex(0x424242) : lv_color_hex(0xFFEA00);
        lv_canvas_draw_rect(canvas, 29, 13, 5, 5, &r_dsc);

        // Green light
        r_dsc.bg_color = lv_color_hex(0x00E676);
        lv_canvas_draw_rect(canvas, 29, 21, 5, 5, &r_dsc);
    }
    else if (alr_code == 4 || alr_code == 5 || alr_code == 18) { // Hazard / Accident
        r_dsc.bg_color = lv_color_hex(0xFF9100);
        r_dsc.bg_opa = LV_OPA_COVER;
        lv_point_t tri[3] = { {19, 3}, {3, 34}, {35, 34} };
        lv_canvas_draw_polygon(canvas, tri, 3, &r_dsc);

        l_dsc.color = lv_color_hex(0x000000);
        l_dsc.width = 3;
        l_dsc.round_start = 1;
        l_dsc.round_end = 1;
        lv_point_t ex1[2] = { {19, 12}, {19, 22} };
        lv_canvas_draw_line(canvas, ex1, 2, &l_dsc);

        r_dsc.bg_color = lv_color_hex(0x000000);
        r_dsc.radius = LV_RADIUS_CIRCLE;
        lv_canvas_draw_rect(canvas, 18, 26, 3, 3, &r_dsc);
    }
    else if (alr_code == 6) { // Traffic Jam
        r_dsc.bg_color = lv_color_hex(0xD50000);
        r_dsc.radius = 4;
        lv_canvas_draw_rect(canvas, 4, 10, 30, 18, &r_dsc);

        r_dsc.bg_color = lv_color_hex(0xFFEB3B);
        r_dsc.radius = 1;
        lv_canvas_draw_rect(canvas, 7, 20, 5, 4, &r_dsc);
        lv_canvas_draw_rect(canvas, 26, 20, 5, 4, &r_dsc);
    }
    else if (alr_code == 9 || alr_code == 21) { // Speed Cam
        r_dsc.bg_color = lv_color_hex(0xFFFFFF);
        r_dsc.border_color = lv_color_hex(0xD50000);
        r_dsc.border_width = 3;
        r_dsc.radius = LV_RADIUS_CIRCLE;
        lv_canvas_draw_rect(canvas, 3, 3, 32, 32, &r_dsc);

        r_dsc.border_width = 0;
        r_dsc.radius = 1;
        r_dsc.bg_color = lv_color_hex(0xD50000);
        lv_canvas_draw_rect(canvas, 9, 12, 9, 12, &r_dsc);
        r_dsc.bg_color = lv_color_hex(0x000000);
        lv_canvas_draw_rect(canvas, 20, 12, 9, 12, &r_dsc);
    }
    else { // Generic warning
        r_dsc.bg_color = lv_color_hex(0xFF9100);
        r_dsc.radius = LV_RADIUS_CIRCLE;
        lv_canvas_draw_rect(canvas, 4, 4, 30, 30, &r_dsc);

        l_dsc.color = lv_color_hex(0xFFFFFF);
        l_dsc.width = 3;
        lv_point_t ex[2] = { {19, 9}, {19, 20} };
        lv_canvas_draw_line(canvas, ex, 2, &l_dsc);

        r_dsc.bg_color = lv_color_hex(0xFFFFFF);
        lv_canvas_draw_rect(canvas, 18, 24, 3, 3, &r_dsc);
    }
}


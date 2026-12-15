#include "hlp_device_config.h"
#include "config.h"
#include "utils/nvs_config.h"
#include "utils/logger.h"
#include "display/display_driver.h"
#include <cstring>
#include <cstdio>

// Only items that the firmware actually applies are advertised.
// Bit positions index the cfg_set mask.
//   bit 0: brightness   (applied immediately via DisplayDriver::setBrightness)
//   bit 1: wifi_enabled (only when ENABLE_WIFI_TRANSPORT; takes effect at next boot)
// show_eta, show_alerts, theme and label are stored in NVS but are not rendered
// by the display yet, so they are not advertised (see report / display owner).
enum CfgBit : uint32_t {
    CFG_BIT_BRIGHTNESS = 1u << 0,
#if ENABLE_WIFI_TRANSPORT
    CFG_BIT_WIFI = 1u << 1,
#endif
};

#if ENABLE_WIFI_TRANSPORT
constexpr int CFG_COUNT = 2;
#else
constexpr int CFG_COUNT = 1;
#endif
constexpr uint32_t CFG_ALL_MASK = (1u << CFG_COUNT) - 1u;

static NvsSettings s_draft;
static uint32_t s_transaction = 0;
static uint32_t s_received_mask = 0;
static int s_received_count = 0;
static int s_expected_count = 0;

// Writes s as a JSON string body (without quotes), escaping ", \ and control chars.
// Returns false if out does not have room.
static bool json_escape(const char* s, char* out, size_t out_size) {
    size_t o = 0;
    for (const char* p = s ? s : ""; *p; ++p) {
        unsigned char c = (unsigned char)*p;
        const char* rep = nullptr;
        char tmp[7];
        if (c == '"')       rep = "\\\"";
        else if (c == '\\') rep = "\\\\";
        else if (c == '\n') rep = "\\n";
        else if (c == '\r') rep = "\\r";
        else if (c == '\t') rep = "\\t";
        else if (c < 0x20) { snprintf(tmp, sizeof(tmp), "\\u%04x", c); rep = tmp; }
        if (rep) {
            size_t n = strlen(rep);
            if (o + n >= out_size) return false;
            memcpy(out + o, rep, n);
            o += n;
        } else {
            if (o + 1 >= out_size) return false;
            out[o++] = (char)c;
        }
    }
    out[o] = '\0';
    return true;
}

static void send_ack(hlp_send_line_t send, void* user, bool ok, const char* field, const char* error) {
    if (!send) return;
    char line[256];
    if (ok) {
        snprintf(line, sizeof(line),
                 "{\"v\":1,\"t\":\"cfg_ack\",\"tx\":%u,\"ok\":true,\"rev\":%u}",
                 s_transaction, NvsConfig::get().config_revision);
    } else {
        char field_esc[128];
        if (!json_escape(field, field_esc, sizeof(field_esc))) {
            field_esc[0] = '\0';
        }
        snprintf(line, sizeof(line),
                 "{\"v\":1,\"t\":\"cfg_ack\",\"tx\":%u,\"ok\":false,\"field\":\"%s\",\"error\":\"%s\"}",
                 s_transaction, field_esc, error ? error : "unknown");
    }
    send(line, user);
}

void hlp_device_config_init() {
    NvsConfig::init();
}

void hlp_device_config_publish(hlp_send_line_t send, void* user) {
    if (!send) return;
    const NvsSettings& active = NvsConfig::get();
    char line[320];

    snprintf(line, sizeof(line),
             "{\"v\":1,\"t\":\"cfg_begin\",\"rev\":%u,\"count\":%d,\"title\":\"Cấu hình HUD\"}",
             active.config_revision, CFG_COUNT);
    send(line, user);

    snprintf(line, sizeof(line),
             "{\"v\":1,\"t\":\"cfg_item\",\"rev\":%u,\"id\":\"brightness\",\"kind\":\"slider\",\"label\":\"Độ sáng\",\"value\":%d,\"min\":10,\"max\":100,\"step\":5}",
             active.config_revision, active.brightness);
    send(line, user);

#if ENABLE_WIFI_TRANSPORT
    snprintf(line, sizeof(line),
             "{\"v\":1,\"t\":\"cfg_item\",\"rev\":%u,\"id\":\"wifi_enabled\",\"kind\":\"toggle\",\"label\":\"WiFi HUD\",\"value\":%s}",
             active.config_revision, active.wifi_enabled ? "true" : "false");
    send(line, user);
#endif

    snprintf(line, sizeof(line),
             "{\"v\":1,\"t\":\"cfg_end\",\"rev\":%u}",
             active.config_revision);
    send(line, user);
}

bool hlp_device_config_handle(const JsonObjectConst& root, hlp_send_line_t send, void* user) {
    const char* type = root["t"] | "";

    if (strcmp(type, "cfg_set_begin") == 0) {
        s_transaction = root["tx"] | 0;
        uint32_t rev = root["rev"] | 0;
        s_expected_count = root["count"] | 0;
        s_received_mask = 0;
        s_received_count = 0;
        s_draft = NvsConfig::get();

        if (rev != s_draft.config_revision || s_expected_count != CFG_COUNT) {
            send_ack(send, user, false, nullptr, "schema revision or count mismatch");
            s_transaction = 0;
        }
        return true;
    }

    if (strcmp(type, "cfg_set") == 0) {
        uint32_t tx = root["tx"] | 0;
        if (!s_transaction || tx != s_transaction) return true;

        const char* id = root["id"] | "";
        bool valid = false;
        uint32_t bit = 0;

        if (strcmp(id, "brightness") == 0) {
            int val = root["value"] | -1;
            if (val >= 10 && val <= 100 && ((val - 10) % 5) == 0) {
                s_draft.brightness = val;
                bit = CFG_BIT_BRIGHTNESS;
                valid = true;
            }
        }
#if ENABLE_WIFI_TRANSPORT
        else if (strcmp(id, "wifi_enabled") == 0) {
            if (root["value"].is<bool>()) {
                s_draft.wifi_enabled = root["value"].as<bool>();
                bit = CFG_BIT_WIFI;
                valid = true;
            }
        }
#endif

        if (valid && (s_received_mask & bit)) {
            valid = false; // duplicate id in same tx
        }
        if (valid) {
            s_received_mask |= bit;
            s_received_count++;
        } else {
            send_ack(send, user, false, id, "unknown item, invalid value or duplicate id");
            s_transaction = 0;
        }
        return true;
    }

    if (strcmp(type, "cfg_set_commit") == 0) {
        uint32_t tx = root["tx"] | 0;
        if (!s_transaction || tx != s_transaction) return true;

        if (s_received_count != s_expected_count || s_received_mask != CFG_ALL_MASK) {
            send_ack(send, user, false, nullptr, "incomplete transaction");
        } else {
            s_draft.config_revision++;
            if (NvsConfig::save(s_draft)) {
                // Apply runtime items now that they are persisted.
                DisplayDriver::setBrightness((uint8_t)s_draft.brightness);
                send_ack(send, user, true, nullptr, nullptr);
            } else {
                send_ack(send, user, false, nullptr, "NVS write failed");
            }
        }
        s_transaction = 0;
        return true;
    }

    return false;
}

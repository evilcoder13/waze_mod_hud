#include "hlp_messages.h"
#include "hlp_device_config.h"
#include "config.h"
#include "utils/logger.h"
#include <Arduino.h>
#include <ArduinoJson.h>
#include <cstdio>
#include <cstring>

static HudState s_current_state;
static bool s_have_frame = false;          // an s frame was accepted in the current session
static volatile uint32_t s_last_rx_ms = 0; // written only from the protocol task

uint32_t hlp_last_rx_ms() {
    return s_last_rx_ms;
}

void hlp_send_dev(hlp_send_line_fn send, void* user, const char* transport, unsigned rate) {
    if (!send) return;
    char line[480];
    snprintf(line, sizeof(line),
             "{\"v\":1,\"t\":\"dev\",\"name\":\"%s\",\"fw\":\"%s\","
             "\"proto\":[1],\"disp\":{\"w\":%d,\"h\":%d,\"color\":1},"
             "\"can\":[\"speed\",\"limit\",\"turn\",\"lanes\",\"street\",\"eta\",\"avgzone\",\"alerts\",\"device_config\"],"
             "\"want\":{\"rate\":%u,\"fields\":[\"nav\",\"spd\",\"lim\",\"over\",\"trn\",\"trn2\",\"dst\",\"exit\",\"lan\","
             "\"st\",\"st2\",\"eta\",\"rmin\",\"rm\",\"rkm\",\"avg\",\"avgL\",\"avgR\",\"avgP\",\"alr\",\"alrD\",\"alrV\",\"alrs\",\"ts\"]},"
             "\"transport\":\"%s\"}",
             HLP_DEVICE_MODEL, FIRMWARE_VERSION, SCREEN_WIDTH, SCREEN_HEIGHT,
             rate, transport ? transport : "spp");
    send(line, user);
    LOG_I("Sent dev declaration (rate=%u, transport=%s)", rate, transport);
}

void hlp_handle_line(const char* line, size_t length, hlp_send_line_fn send,
                     hlp_state_update_fn on_state, void* user) {
    if (!line || length == 0) return;

    StaticJsonDocument<768> doc;
    DeserializationError err = deserializeJson(doc, line);
    if (err) {
        LOG_W("JSON parse error: %s", err.c_str());
        return;
    }

    JsonObjectConst root = doc.as<JsonObjectConst>();
    int v = root["v"] | 0;
    if (v != 1) {
        return; // Drop unsupported protocol version
    }

    const char* t = root["t"] | "";
    if (!*t) return;

    // Every valid message counts as link activity (PROTOCOL_NOTES §5).
    s_last_rx_ms = millis();

    // 1. Ping: answer pong immediately, before any other work
    if (strcmp(t, "ping") == 0) {
        if (send) {
            send("{\"v\":1,\"t\":\"pong\"}", user);
        }
        return;
    }

    // 2. Handshake (hi): session identity, then publish the config schema.
    //    Handled here, before device-config dispatch, so it is never swallowed.
    if (strcmp(t, "hi") == 0) {
        bool has_sess = root.containsKey("sess");
        uint32_t new_sess = root["sess"] | 0;
        // Missing sess (old Waze Mod): treated as sess=0 and state is NOT cleared.
        bool cleared = has_sess && new_sess != s_current_state.sess;
        if (cleared) {
            LOG_I("New HLP session id=%u detected, resetting state cache", new_sess);
            HlpState::reset(s_current_state);
            s_have_frame = false;
        }
        s_current_state.sess = has_sess ? new_sess : 0;
        LOG_I("Handshake hi acknowledged. Rate=%d", root["rate"] | 0);
        if (cleared && on_state) {
            on_state(s_current_state, user);
        }
        hlp_device_config_publish(send, user);
        return;
    }

    // 3. Device config (cfg_set_begin / cfg_set / cfg_set_commit)
    if (hlp_device_config_handle(root, send, user)) {
        return;
    }

    // 4. State update snapshot, ordered by (sess, ts) per PROTOCOL_NOTES §8.
    //    s frames carry no sess; the session is the one from the last hi.
    if (strcmp(t, "s") == 0) {
        bool has_ts = root.containsKey("ts");
        uint32_t ts = root["ts"] | 0;
        if (s_have_frame && has_ts && ts <= s_current_state.ts) {
            LOG_D("Discarding stale s frame ts=%u (last=%u)", ts, s_current_state.ts);
            return;
        }

        HudState next = s_current_state;
        if (!HlpState::decodeState(line, next)) {
            return;
        }
        next.sess = s_current_state.sess;
        next.last_rx_ms = s_last_rx_ms;
        s_current_state = next;
        s_have_frame = true;
        if (on_state) {
            on_state(s_current_state, user);
        }
        return;
    }
}

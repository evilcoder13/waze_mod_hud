#include <Arduino.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include <freertos/queue.h>
#include <freertos/semphr.h>

#include "config.h"
#include "utils/logger.h"
#include "utils/nvs_config.h"
#include "hlp/hlp_core.h"
#include "hlp/hlp_messages.h"
#include "hlp/hlp_state.h"
#include "transport/spp_transport.h"
#if ENABLE_WIFI_TRANSPORT
#include "transport/wifi_transport.h"
#endif
#include "display/display_driver.h"
#include "display/hud_screen.h"

// ==========================================
// Globals & Handles
// ==========================================
static QueueHandle_t s_hlp_queue = nullptr;
static SemaphoreHandle_t s_state_mutex = nullptr;
static SemaphoreHandle_t s_lvgl_mutex = nullptr;

static HudState s_active_hud_state;
static HlpRx s_hlp_rx;
static uint8_t s_active_transport = 0; // 0 = SPP, 1 = WiFi (WiFi only if ENABLE_WIFI_TRANSPORT)

static void sendLineToActiveTransport(const char* line, void* user) {
    if (!line) return;
#if ENABLE_WIFI_TRANSPORT
    if (s_active_transport == 1) {
        WifiTransport::sendLine(line);
        return;
    }
#endif
    SppTransport::sendLine(line);
}

static void onHlpStateUpdate(const HudState& state, void* user) {
    if (s_state_mutex && xSemaphoreTake(s_state_mutex, pdMS_TO_TICKS(10)) == pdTRUE) {
        s_active_hud_state = state;
        xSemaphoreGive(s_state_mutex);
    }
}

static void onHlpLineParsed(const char* line, size_t length, void* user) {
    hlp_handle_line(line, length, sendLineToActiveTransport, onHlpStateUpdate, user);
}

// Protocol Task: handles framing, handshake, stale detection, UI dispatch
static void setScreenIfChanged(ScreenState& current, ScreenState next) {
    if (current == next) return;
    current = next;
    if (s_lvgl_mutex && xSemaphoreTake(s_lvgl_mutex, pdMS_TO_TICKS(20)) == pdTRUE) {
        HudScreen::setScreenState(next);
        xSemaphoreGive(s_lvgl_mutex);
    }
}

static void protocolTask(void* param) {
    LOG_I("protocolTask started on Core %d", xPortGetCoreID());

    hlp_rx_init(&s_hlp_rx, onHlpLineParsed, nullptr);

    bool was_spp_connected = false;
    ScreenState current_screen = ScreenState::CONNECTING;

    // Apply the initial screen (current_screen already starts as CONNECTING).
    if (s_lvgl_mutex && xSemaphoreTake(s_lvgl_mutex, pdMS_TO_TICKS(50)) == pdTRUE) {
        HudScreen::setScreenState(ScreenState::CONNECTING);
        xSemaphoreGive(s_lvgl_mutex);
    }

    TransportChunk chunk;

    while (true) {
        bool spp_up = SppTransport::isConnected();
#if ENABLE_WIFI_TRANSPORT
        bool wifi_up = WifiTransport::isConnected();
#else
        bool wifi_up = false;
#endif

        // 1. Detect Connection Changes
        if (spp_up && !was_spp_connected) {
            LOG_I("SPP connected, initiating HLP handshake");
            s_active_transport = 0;
            vTaskDelay(pdMS_TO_TICKS(100));
            hlp_send_dev(sendLineToActiveTransport, nullptr, "spp", HLP_WANT_RATE_SPP);
        } else if (!spp_up && was_spp_connected) {
            LOG_W("SPP disconnected");
        }
        was_spp_connected = spp_up;

#if ENABLE_WIFI_TRANSPORT
        static bool was_wifi_connected = false;
        if (wifi_up && !was_wifi_connected) {
            if (!spp_up) {
                LOG_I("WiFi WS connected and SPP inactive, switching to WiFi transport");
                s_active_transport = 1;
                hlp_send_dev(sendLineToActiveTransport, nullptr, "wifi", HLP_WANT_RATE_WIFI);
            }
        }
        was_wifi_connected = wifi_up;
#endif

        // 2. Consume incoming bytes from transports
        if (xQueueReceive(s_hlp_queue, &chunk, pdMS_TO_TICKS(20)) == pdTRUE) {
#if ENABLE_WIFI_TRANSPORT
            // Prioritize SPP over WiFi
            if (spp_up && chunk.transport_id == 1) {
                // Drop WiFi packet if SPP is active
            } else
#endif
            {
                s_active_transport = chunk.transport_id;
                hlp_rx_feed(&s_hlp_rx, chunk.bytes, chunk.length);
            }
        }

        // 3. Stale & State Machine Handling
        uint32_t now = millis();
        bool link_up = spp_up || wifi_up;

        if (!link_up) {
            setScreenIfChanged(current_screen, ScreenState::CONNECTING);
            continue;
        }

        // Link-loss detection uses the last valid message of ANY type (incl. ping).
        uint32_t last_rx = hlp_last_rx_ms();
        if (last_rx == 0) {
            continue; // connected, nothing received yet
        }

        if (now - last_rx > HLP_STALE_TIMEOUT_MS) {
            setScreenIfChanged(current_screen, ScreenState::NO_SIGNAL);
            continue;
        }

        setScreenIfChanged(current_screen, ScreenState::HUD_ACTIVE);

        // Snapshot the state under the state mutex. If it is busy, keep the
        // last good frame on screen rather than rendering zeroed state.
        HudState state_copy;
        bool have_copy = false;
        if (s_state_mutex && xSemaphoreTake(s_state_mutex, pdMS_TO_TICKS(10)) == pdTRUE) {
            state_copy = s_active_hud_state;
            have_copy = true;
            xSemaphoreGive(s_state_mutex);
        }
        if (!have_copy) {
            continue;
        }

        if (s_lvgl_mutex && xSemaphoreTake(s_lvgl_mutex, pdMS_TO_TICKS(20)) == pdTRUE) {
            HudScreen::updateData(state_copy);
            xSemaphoreGive(s_lvgl_mutex);
        }
    }
}

// ==========================================
// Arduino Setup & Loop
// ==========================================
void setup() {
    Serial.begin(SERIAL_BAUD);
    delay(200);

    LOG_I("=================================");
    LOG_I(" WazeHUD CYD v%s Starting... ", FIRMWARE_VERSION);
    LOG_I("=================================");

    // 1. Load NVS Settings
    NvsConfig::init();

    // 2. Initialize Queues and Synchronization Mutexes
    s_hlp_queue   = xQueueCreate(16, sizeof(TransportChunk));
    s_state_mutex = xSemaphoreCreateMutex();
    s_lvgl_mutex  = xSemaphoreCreateMutex();

    // 3. Initialize Display & LVGL
    DisplayDriver::init(s_lvgl_mutex);

    // 4. Start Transports
    SppTransport::init(s_hlp_queue, DEVICE_NAME);
#if ENABLE_WIFI_TRANSPORT
    WifiTransport::init(s_hlp_queue);
#endif

    // 5. Start Core 1 Render Task & Core 0 Protocol Task
    DisplayDriver::startRenderTask();

    xTaskCreatePinnedToCore(
        protocolTask,
        "protocol",
        STACK_PROTOCOL,
        nullptr,
        PRIO_PROTOCOL,
        nullptr,
        CORE_PROTOCOL
    );

    LOG_I("System initialization complete, running FreeRTOS tasks");
}

void loop() {
    // Everything handled by FreeRTOS tasks
    vTaskDelay(pdMS_TO_TICKS(1000));
}

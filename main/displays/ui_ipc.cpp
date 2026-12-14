#include <string.h>
#include <stdlib.h>

#include <atomic>

#include "ui_ipc.h"

static std::atomic<bool> s_screenDark{false};

QueueHandle_t g_ui_queue = NULL;

void ui_ipc_init(void) {
    g_ui_queue = xQueueCreate(/*len*/ 8, sizeof(ui_msg_t));
}

bool ui_send_show_qr() {
    ui_msg_t m = { .type = UI_CMD_SHOW_QR, .payload = nullptr };
    if (xQueueSend(g_ui_queue, &m, 0) != pdTRUE) {
        return false;
    }
    return true;
}

bool ui_send_hide_qr() {
    ui_msg_t m = { .type = UI_CMD_HIDE_QR, .payload = nullptr };
    if (xQueueSend(g_ui_queue, &m, 0) != pdTRUE) {
        return false;
    }
    return true;
}

bool ui_send_identify(uint32_t duration_ms) {
    ui_msg_t m = { .type = UI_CMD_IDENTIFY, .payload = nullptr,
                   .param = duration_ms ? duration_ms : 60000 };
    if (xQueueSend(g_ui_queue, &m, 0) != pdTRUE) {
        return false;
    }
    return true;
}


bool ui_send_set_dark(bool dark) {
    if (!g_ui_queue) {
        return false;
    }
    ui_msg_t m = { .type = UI_CMD_SET_DARK, .payload = nullptr, .param = dark ? 1u : 0u };
    if (xQueueSend(g_ui_queue, &m, 0) != pdTRUE) {
        return false;
    }
    return true;
}

bool ui_send_sleep(void) {
    if (!g_ui_queue) {
        return false;
    }
    ui_msg_t m = { .type = UI_CMD_SLEEP, .payload = nullptr, .param = 0 };
    return xQueueSend(g_ui_queue, &m, 0) == pdTRUE;
}

bool ui_is_screen_dark(void) {
    return s_screenDark.load();
}

void ui_set_screen_dark_state(bool dark) {
    s_screenDark.store(dark);
}

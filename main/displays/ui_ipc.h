// ui_ipc.h
#pragma once
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"

typedef enum
{
    UI_CMD_SHOW_QR,
    UI_CMD_HIDE_QR,
    UI_CMD_IDENTIFY,      // blink display for identify; param = duration_ms (0 = default 60s)
    UI_CMD_SET_DARK,      // night mode; param = 1 (dark) / 0 (normal)
    UI_CMD_SLEEP,         // sleep mode: screen off until restart
} ui_cmd_t;

typedef struct
{
    ui_cmd_t type;
    void *payload;  // e.g., char* uri (heap)
    uint32_t param; // e.g., max_px or timeout
} ui_msg_t;

extern QueueHandle_t g_ui_queue;

void ui_ipc_init(void);
bool ui_send_show_qr();
bool ui_send_hide_qr();
bool ui_send_identify(uint32_t duration_ms);  // 0 = use default (60s)
bool ui_send_set_dark(bool dark);
bool ui_send_sleep(void);

// night mode state, written by the display task, read by the http server
bool ui_is_screen_dark(void);
void ui_set_screen_dark_state(bool dark);

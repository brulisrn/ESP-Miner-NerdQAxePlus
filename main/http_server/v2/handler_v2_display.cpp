#include "handler_v2_display.h"

#include "esp_http_server.h"
#include "esp_log.h"

#include "ArduinoJson.h"
#include "psram_allocator.h"
#include "global_state.h"
#include "http_cors.h"
#include "http_utils.h"
#include "ui_ipc.h"

static const char *TAG = "http_v2_display";

static esp_err_t sendDisplayState(httpd_req_t *req, bool dark)
{
    PSRAMAllocator allocator;
    JsonDocument doc(&allocator);
    doc["dark"] = dark;
    return sendJsonResponse(req, doc);
}

esp_err_t GET_V2_display(httpd_req_t *req)
{
    ConGuard g(http_server, req);

    if (is_network_allowed(req) != ESP_OK) {
        return httpd_resp_send_err(req, HTTPD_401_UNAUTHORIZED, "Unauthorized");
    }

    httpd_resp_set_type(req, "application/json");
    if (set_cors_headers(req) != ESP_OK) {
        httpd_resp_send_500(req);
        return ESP_FAIL;
    }

    return sendDisplayState(req, ui_is_screen_dark());
}

esp_err_t POST_V2_display(httpd_req_t *req)
{
    ConGuard g(http_server, req);

    if (is_network_allowed(req) != ESP_OK) {
        return httpd_resp_send_err(req, HTTPD_401_UNAUTHORIZED, "Unauthorized");
    }

    httpd_resp_set_type(req, "application/json");
    if (set_cors_headers(req) != ESP_OK) {
        httpd_resp_send_500(req);
        return ESP_FAIL;
    }

    PSRAMAllocator allocator;
    JsonDocument doc(&allocator);

    esp_err_t err = getJsonData(req, doc);
    if (err != ESP_OK) {
        return err;
    }

    if (!doc["dark"].is<bool>()) {
        return httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST, "missing 'dark' (bool)");
    }

    const bool dark = doc["dark"].as<bool>();
    if (!ui_send_set_dark(dark)) {
        ESP_LOGE(TAG, "ui queue full");
        return httpd_resp_send_err(req, HTTPD_500_INTERNAL_SERVER_ERROR, "display busy, try again");
    }

    ESP_LOGI(TAG, "night mode %s via API", dark ? "on" : "off");
    // the display task applies it within a few ms; report the requested state
    return sendDisplayState(req, dark);
}

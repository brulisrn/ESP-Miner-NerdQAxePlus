#include "handler_v2_sleep.h"

#include "esp_http_server.h"
#include "esp_log.h"

#include "ArduinoJson.h"
#include "psram_allocator.h"
#include "global_state.h"
#include "http_cors.h"
#include "http_utils.h"
#include "nvs_config.h"

static const char *TAG = "http_v2_sleep";

static esp_err_t sendSleepState(httpd_req_t *req)
{
    PSRAMAllocator allocator;
    JsonDocument doc(&allocator);
    PowerManagementTask::SleepPhase phase = POWER_MANAGEMENT_MODULE.getSleepPhase();
    doc["sleeping"]    = phase != PowerManagementTask::SleepPhase::Awake;
    doc["phase"]       = PowerManagementTask::sleepPhaseName(phase);
    doc["reason"]      = PowerManagementTask::sleepReasonName(POWER_MANAGEMENT_MODULE.getSleepReason());
    doc["sleepTemp"]   = Config::getSleepTemp();
    doc["seconds"]     = POWER_MANAGEMENT_MODULE.getSleepSeconds();
    doc["triggerTemp"] = POWER_MANAGEMENT_MODULE.getSleepTriggerTemp();
    return sendJsonResponse(req, doc);
}

static esp_err_t prepare(httpd_req_t *req)
{
    if (is_network_allowed(req) != ESP_OK) {
        httpd_resp_send_err(req, HTTPD_401_UNAUTHORIZED, "Unauthorized");
        return ESP_FAIL;
    }
    httpd_resp_set_type(req, "application/json");
    if (set_cors_headers(req) != ESP_OK) {
        httpd_resp_send_500(req);
        return ESP_FAIL;
    }
    return ESP_OK;
}

esp_err_t GET_V2_sleep(httpd_req_t *req)
{
    ConGuard g(http_server, req);
    if (prepare(req) != ESP_OK) {
        return ESP_OK;
    }
    return sendSleepState(req);
}

esp_err_t POST_V2_sleep(httpd_req_t *req)
{
    ConGuard g(http_server, req);
    if (prepare(req) != ESP_OK) {
        return ESP_OK;
    }

    PSRAMAllocator allocator;
    JsonDocument doc(&allocator);
    esp_err_t err = getJsonData(req, doc);
    if (err != ESP_OK) {
        return err;
    }

    if (doc["sleepTemp"].is<uint16_t>()) {
        uint16_t t = doc["sleepTemp"].as<uint16_t>();
        if (t != 0 && (t < 40 || t > 95)) {
            return httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST, "sleepTemp must be 0 (off) or 40..95");
        }
        Config::setSleepTemp(t);
        ESP_LOGI(TAG, "sleep temperature set to %u°C via API", t);
    }

    if (doc["wake"].is<bool>() && doc["wake"].as<bool>()) {
        ESP_LOGW(TAG, "wake requested via API - restarting");
        httpd_resp_sendstr(req, "{\"waking\":true}");
        vTaskDelay(pdMS_TO_TICKS(1000));
        POWER_MANAGEMENT_MODULE.restart();
        return ESP_OK;  // unreachable
    }

    if (doc["sleep"].is<bool>() && doc["sleep"].as<bool>()) {
        ESP_LOGW(TAG, "sleep requested via API");
        POWER_MANAGEMENT_MODULE.requestSleep();
    }

    return sendSleepState(req);
}

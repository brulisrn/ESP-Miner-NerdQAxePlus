#pragma once
#include "esp_http_server.h"

// Night mode (display dark) control for the dashboard.
//   GET  /api/v2/display            -> {"dark": bool}
//   POST /api/v2/display {"dark":b} -> {"dark": bool}
esp_err_t GET_V2_display(httpd_req_t *req);
esp_err_t POST_V2_display(httpd_req_t *req);

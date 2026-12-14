#pragma once
#include "esp_http_server.h"

// Sleep mode: when the chip temperature reaches sleepTemp the miner switches its ASICs off,
// runs the fan for 5 minutes, then turns the fan and screen off. Only a restart resumes mining
// (POST /api/system/restart, a button press, or {"wake": true} here).
//   GET  /api/v2/sleep  -> {"sleeping", "phase", "reason", "sleepTemp", "seconds", "triggerTemp"}
//   POST /api/v2/sleep  {"sleep": true}      -> go to sleep now
//                       {"wake": true}       -> restart and resume mining
//                       {"sleepTemp": 0|40..95} -> set the limit (0 = off)
esp_err_t GET_V2_sleep(httpd_req_t *req);
esp_err_t POST_V2_sleep(httpd_req_t *req);

#pragma once
// Narrow host fake for the real ui_language.cpp; firmware builds use ESP-IDF's nvs.h.
#include <cstdint>
using nvs_handle_t=uint32_t;
using esp_err_t=int;
enum nvs_open_mode_t { NVS_READONLY, NVS_READWRITE };
constexpr esp_err_t ESP_OK=0;
esp_err_t nvs_open(const char *,nvs_open_mode_t,nvs_handle_t *);
esp_err_t nvs_get_u8(nvs_handle_t,const char *,uint8_t *);
esp_err_t nvs_set_u8(nvs_handle_t,const char *,uint8_t);
esp_err_t nvs_commit(nvs_handle_t);
void nvs_close(nvs_handle_t);

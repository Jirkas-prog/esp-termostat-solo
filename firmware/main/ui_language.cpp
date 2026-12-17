#include "ui_language.h"
#include "nvs.h"
#include <atomic>
using solo::UiLanguage;
static std::atomic<UiLanguage> language{UiLanguage::Czech};
UiLanguage ui_language() { return language.load(); }
void load_ui_language() {
    language.store(UiLanguage::Czech);
    nvs_handle_t h;
    if(nvs_open("solo_ui",NVS_READONLY,&h)!=ESP_OK) return;
    uint8_t chosen;
    if(nvs_get_u8(h,"lcd_language",&chosen)==ESP_OK && chosen<=1) language.store(static_cast<UiLanguage>(chosen));
    nvs_close(h);
}
bool set_ui_language(UiLanguage chosen) {
    if(chosen!=UiLanguage::English && chosen!=UiLanguage::Czech) return false;
    nvs_handle_t h;
    if(nvs_open("solo_ui",NVS_READWRITE,&h)!=ESP_OK) return false;
    bool ok=nvs_set_u8(h,"lcd_language",static_cast<uint8_t>(chosen))==ESP_OK && nvs_commit(h)==ESP_OK;
    nvs_close(h);
    if(ok) language.store(chosen);
    return ok;
}

#include "nvs.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <optional>
#define CHECK(condition) do { if (!(condition)) { std::fprintf(stderr,"FAIL line %d: %s\n",__LINE__,#condition); std::exit(1); } } while (0)
static std::optional<uint8_t> stored,pending;
static bool failOpen=false,failRead=false,failWrite=false,failCommit=false;
static int opened=0,closed=0;
esp_err_t nvs_open(const char *name,nvs_open_mode_t,nvs_handle_t *h) {
    CHECK(!std::strcmp(name,"solo_ui"));
    if (failOpen) return -1;
    ++opened; *h=1; return ESP_OK;
}
esp_err_t nvs_get_u8(nvs_handle_t,const char *key,uint8_t *value) {
    CHECK(!std::strcmp(key,"lcd_language"));
    if (!stored || failRead) return -1;
    *value=*stored; return ESP_OK;
}
esp_err_t nvs_set_u8(nvs_handle_t,const char *key,uint8_t value) {
    CHECK(!std::strcmp(key,"lcd_language"));
    if (failWrite) return -1;
    pending=value; return ESP_OK;
}
esp_err_t nvs_commit(nvs_handle_t) {
    if (failCommit) return -1;
    CHECK(pending); stored=pending; return ESP_OK;
}
void nvs_close(nvs_handle_t) { ++closed; pending.reset(); }
#include "../firmware/main/ui_language.cpp"
int main() {
    load_ui_language(); CHECK(ui_language()==UiLanguage::Czech);
    for (auto chosen:{UiLanguage::English,UiLanguage::Czech}) {
        CHECK(set_ui_language(chosen));
        CHECK(ui_language()==chosen && *stored==static_cast<uint8_t>(chosen));
        load_ui_language(); CHECK(ui_language()==chosen);
    }
    stored=uint8_t(255); load_ui_language(); CHECK(ui_language()==UiLanguage::Czech);
    stored=uint8_t(0); failRead=true; load_ui_language(); CHECK(ui_language()==UiLanguage::Czech); failRead=false;
    CHECK(set_ui_language(UiLanguage::English));
    for (bool *failure:{&failOpen,&failWrite,&failCommit}) {
        *failure=true;
        CHECK(!set_ui_language(UiLanguage::Czech));
        CHECK(ui_language()==UiLanguage::English && stored==0);
        *failure=false;
        load_ui_language(); CHECK(ui_language()==UiLanguage::English);
    }
    const int count=opened;
    CHECK(!set_ui_language(static_cast<UiLanguage>(2)) && opened==count);
    failOpen=true; load_ui_language(); CHECK(ui_language()==UiLanguage::Czech);
    CHECK(opened==closed);
    puts("PASS: real language store, EN/CZ restart, missing/corrupt NVS, open/read/write/commit failures, namespace isolation");
}

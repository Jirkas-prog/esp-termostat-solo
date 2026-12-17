#pragma once
#include <cstdint>
#include <cstring>
namespace solo {
enum class UiLanguage : uint8_t { English=0,Czech=1 };
inline bool parse_ui_language(const char *code,UiLanguage &language) {
    if(code && !std::strcmp(code,"en")) { language=UiLanguage::English; return true; }
    if(code && !std::strcmp(code,"cs")) { language=UiLanguage::Czech; return true; }
    return false;
}
inline const char *language_code(UiLanguage language) { return language==UiLanguage::English?"en":"cs"; }
}

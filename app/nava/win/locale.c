// The locale facts Blood's standard library does not expose: the Windows display language and
// the user's regional format. One small query, no allocation.
#include <windows.h>
#include <stdint.h>

int32_t nv_locale_is_persian(void) {
    if (PRIMARYLANGID(GetUserDefaultUILanguage()) == LANG_PERSIAN) return 1;
    wchar_t name[LOCALE_NAME_MAX_LENGTH];
    int n = GetUserDefaultLocaleName(name, LOCALE_NAME_MAX_LENGTH);
    if (n >= 2) {
        wchar_t a = name[0], b = name[1], c = n >= 3 ? name[2] : 0;
        if (a >= L'A' && a <= L'Z') a = (wchar_t)(a - L'A' + L'a');
        if (b >= L'A' && b <= L'Z') b = (wchar_t)(b - L'A' + L'a');
        if (a == L'f' && b == L'a' && (c == 0 || c == L'-' || c == L'_')) return 1;
    }
    return 0;
}

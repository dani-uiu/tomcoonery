// Where he keeps his memory on Windows, and starting with Windows.
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <shlobj.h>
#include <stdio.h>
#include "../save.h"
#include "../words.h"

static bool path(wchar_t *out, bool make) {
    wchar_t *base = 0;
    if (SHGetKnownFolderPath(&FOLDERID_RoamingAppData, 0, 0, &base) != S_OK) return false;
    swprintf(out, MAX_PATH, L"%ls\\Tomcoonery", base);
    CoTaskMemFree(base);
    if (make) CreateDirectoryW(out, 0);
    wcscat(out, L"\\raccoon.ini");
    return true;
}
void save_load(void) {
    save_defaults();
    wchar_t p[MAX_PATH]; FILE *f;
    if (!path(p, false) || !(f = _wfopen(p, L"rb"))) return;
    save_parse(f);
    fclose(f);
}

void save_write(void) {
    wchar_t p[MAX_PATH], tmp[MAX_PATH]; FILE *f;
    if (!path(p, true)) return;
    swprintf(tmp, MAX_PATH, L"%ls.new", p);
    if (!(f = _wfopen(tmp, L"wb"))) return;
    save_emit(f);
    fclose(f);
    MoveFileExW(tmp, p, MOVEFILE_REPLACE_EXISTING);
}

#define RUN_KEY L"Software\\Microsoft\\Windows\\CurrentVersion\\Run"
bool autostart_get(void) {
    HKEY k; bool on = false;
    if (RegOpenKeyExW(HKEY_CURRENT_USER, RUN_KEY, 0, KEY_READ, &k) == ERROR_SUCCESS) {
        on = RegQueryValueExW(k, L"Tomcoonery", 0, 0, 0, 0) == ERROR_SUCCESS;
        RegCloseKey(k);
    }
    return on;
}
void autostart_set(bool on) {
    HKEY k;
    if (RegOpenKeyExW(HKEY_CURRENT_USER, RUN_KEY, 0, KEY_SET_VALUE, &k) != ERROR_SUCCESS) return;
    if (on) {
        wchar_t exe[MAX_PATH], cmd[MAX_PATH + 4];
        GetModuleFileNameW(0, exe, MAX_PATH);
        swprintf(cmd, MAX_PATH + 4, L"\"%ls\"", exe);
        RegSetValueExW(k, L"Tomcoonery", 0, REG_SZ, (const BYTE *)cmd, (DWORD)(wcslen(cmd) + 1) * 2);
    } else RegDeleteValueW(k, L"Tomcoonery");
    RegCloseKey(k);
}

int lang_guess(void) { return PRIMARYLANGID(GetUserDefaultUILanguage()) == LANG_SPANISH; }
uint32_t plat_ticks(void) { return GetTickCount(); }

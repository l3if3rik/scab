// Only the OS picker lives here. Documents and save decisions belong to Blood.
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <commdlg.h>
#include <stdint.h>
#include <limits.h>

int64_t scab_dialog_pick(uint64_t save, const uint8_t *initial, uint64_t len,
                         uint8_t *out, uint64_t cap) {
    wchar_t path[32768] = {0};
    if (len > INT_MAX || cap > INT_MAX) return -1;
    if (len && !MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS,
            (const char *)initial, (int)len, path, 32767)) return -1;
    OPENFILENAMEW d = {0};
    d.lStructSize = sizeof(d);
    d.hwndOwner = GetActiveWindow();
    d.lpstrFilter = L"Text files\0*.txt\0All files\0*.*\0\0";
    d.lpstrFile = path;
    d.nMaxFile = 32768;
    d.lpstrTitle = save ? L"Save As" : L"Open File";
    d.Flags = OFN_EXPLORER | OFN_NOCHANGEDIR | OFN_PATHMUSTEXIST |
              (save ? OFN_OVERWRITEPROMPT : OFN_FILEMUSTEXIST);
    if (!(save ? GetSaveFileNameW(&d) : GetOpenFileNameW(&d)))
        return CommDlgExtendedError() ? -1 : 0;
    int n = WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS, path, -1,
                               (char *)out, (int)cap, NULL, NULL);
    return n ? n - 1 : -1;
}

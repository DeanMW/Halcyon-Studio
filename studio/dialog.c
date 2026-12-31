#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <commdlg.h>
#include <shlwapi.h>
#include <stdlib.h>

// Select Blood's software renderer before the first window. Keep this local
// to Studio and allow --gpu for comparisons on other driver versions.
int studio_prepare_window(void) {
    return _putenv_s("BLOOD_UI_FORCE_WARP", "1");
}

// 0 opens a project, Vial backup or legacy lighting file. 1 saves a project.
// 2 exports a new copy of the current Vial document without overwriting.
int studio_choose_file(int action, unsigned char *out, size_t capacity) {
    if (action < 0 || action > 2 || !capacity || capacity > INT_MAX) return -1;
    WCHAR *path = calloc(32768, sizeof(WCHAR));
    if (!path) return -1;
    OPENFILENAMEW dialog = { .lStructSize = sizeof(dialog), .hwndOwner = GetActiveWindow(),
        .lpstrFile = path, .nMaxFile = 32768,
        .Flags = OFN_EXPLORER | OFN_NOCHANGEDIR | OFN_PATHMUSTEXIST | OFN_HIDEREADONLY };
    if (action == 0) {
        dialog.lpstrTitle = L"Open layout or profile";
        dialog.lpstrFilter = L"Supported files\0*.halcyon;*.vil;*.json\0";
        dialog.Flags |= OFN_FILEMUSTEXIST;
    } else {
        dialog.lpstrTitle = action == 1 ? L"Save Studio profile as" : L"Export current Vial layout";
        dialog.lpstrFilter = action == 1 ? L"Halcyon Studio\0*.halcyon\0" : L"Vial layout\0*.vil\0";
        dialog.lpstrDefExt = action == 1 ? L"halcyon" : L"vil";
        dialog.Flags |= OFN_OVERWRITEPROMPT;
    }
    int result = 0;
    if (action ? GetSaveFileNameW(&dialog) : GetOpenFileNameW(&dialog)) {
        const WCHAR *ext = PathFindExtensionW(path);
        if (action && _wcsicmp(ext, action == 1 ? L".halcyon" : L".vil")) result = -2;
        else if (action == 2 && GetFileAttributesW(path) != INVALID_FILE_ATTRIBUTES) result = -3;
        else {
            int n = WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS, path, -1,
                                        (char *)out, (int)capacity, NULL, NULL);
            result = n ? n - 1 : -1;
        }
    } else if (CommDlgExtendedError()) result = -1;
    free(path);
    return result;
}

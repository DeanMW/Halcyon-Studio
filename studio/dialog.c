#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <commdlg.h>
#include <shlwapi.h>
#include <stdio.h>
#include <stdlib.h>

#define PATH_SIZE 32768

// Packaged builds carry an icon that Blood does not put on its window.
static HHOOK first_window;
static LRESULT CALLBACK show_icon(int code, WPARAM w, LPARAM l) {
    LRESULT result = CallNextHookEx(first_window, code, w, l);
    if (code == HCBT_ACTIVATE) {
        HMODULE app = GetModuleHandleW(NULL);
        for (int large = 0; large < 2; large++) {
            int size = GetSystemMetrics(large ? SM_CXICON : SM_CXSMICON);
            HANDLE icon = LoadImageW(app, MAKEINTRESOURCEW(1), IMAGE_ICON, size, size, LR_SHARED);
            if (icon) SendMessageW((HWND)w, WM_SETICON, large ? ICON_BIG : ICON_SMALL, (LPARAM)icon);
        }
        UnhookWindowsHookEx(first_window);
    }
    return result;
}

// Select Blood's software renderer before the first window. Keep this local
// to Studio and allow --gpu for comparisons on other driver versions.
int studio_prepare_window(void) {
    first_window = SetWindowsHookExW(WH_CBT, show_icon, NULL, GetCurrentThreadId());
    return _putenv_s("BLOOD_UI_FORCE_WARP", "1");
}

// 0 opens a project, Vial backup or legacy lighting file. 1 saves a project.
// 2 exports a new copy of the current Vial document without overwriting.
// Returns 1 with a path, 0 when cancelled.
static int choose(int action, HWND owner, WCHAR *path) {
    OPENFILENAMEW dialog = { .lStructSize = sizeof(dialog), .hwndOwner = owner,
        .lpstrFile = path, .nMaxFile = PATH_SIZE,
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
    if (!(action ? GetSaveFileNameW(&dialog) : GetOpenFileNameW(&dialog))) return CommDlgExtendedError() ? -1 : 0;
    const WCHAR *ext = PathFindExtensionW(path);
    if (action && _wcsicmp(ext, action == 1 ? L".halcyon" : L".vil")) return -2;
    if (action == 2 && GetFileAttributesW(path) != INVALID_FILE_ATTRIBUTES) return -3;
    return 1;
}

int studio_choose_file(int action, unsigned char *out, size_t capacity) {
    if (action < 0 || action > 2 || !capacity || capacity > INT_MAX) return -1;
    WCHAR *path = calloc(PATH_SIZE, sizeof(WCHAR));
    if (!path) return -1;
    int result = choose(action, GetActiveWindow(), path);
    if (result == 1) {
        int n = WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS, path, -1,
                                    (char *)out, (int)capacity, NULL, NULL);
        result = n ? n - 1 : -1;
    }
    free(path);
    return result;
}

// Blood has no close hook, so the window procedure is wrapped on the UI thread.
// Everything needed to save is held here, so closing never waits on the app loop.
static struct {
    HWND window;
    WNDPROC next;
    HHOOK labels;
    unsigned char *project;
    size_t size;
    WCHAR names[64];
    BOOL asking;
} guard;

static LRESULT CALLBACK name_buttons(int code, WPARAM w, LPARAM l) {
    if (code == HCBT_ACTIVATE && GetDlgItem((HWND)w, IDYES)) {
        SetDlgItemTextW((HWND)w, IDYES, L"Save...");
        SetDlgItemTextW((HWND)w, IDNO, L"Don't save");
    }
    return CallNextHookEx(guard.labels, code, w, l);
}

// Write beside the target and swap, so a failed save never damages an existing file.
static BOOL write_project(const WCHAR *path, const unsigned char *project, DWORD size) {
    WCHAR *part = calloc(PATH_SIZE + 8, sizeof(WCHAR));
    if (!part) return FALSE;
    wcscpy_s(part, PATH_SIZE, path);
    wcscat_s(part, PATH_SIZE + 8, L".part");
    HANDLE file = CreateFileW(part, GENERIC_WRITE, 0, NULL, CREATE_NEW, FILE_ATTRIBUTE_NORMAL, NULL);
    BOOL ok = FALSE;
    if (file != INVALID_HANDLE_VALUE) {
        DWORD wrote = 0;
        ok = WriteFile(file, project, size, &wrote, NULL) && wrote == size && FlushFileBuffers(file);
        if (!CloseHandle(file)) ok = FALSE;
        if (ok) ok = MoveFileExW(part, path, MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH);
        if (!ok) DeleteFileW(part);
    }
    free(part);
    return ok;
}

// 0 keeps the draft, 1 lets it go and 2 means it was saved first.
static int may_discard(HWND window, const WCHAR *reason) {
    // A keyboard save can finish and clear the guard while the question is open.
    DWORD size = (DWORD)guard.size;
    unsigned char *project = malloc(size);
    if (project) memcpy(project, guard.project, size);
    WCHAR text[256];
    swprintf_s(text, 256, L"These changes are not saved to a file or the keyboard:\n\n%ls\n\nSave them in a Studio project before %ls?", guard.names, reason);
    guard.labels = SetWindowsHookExW(WH_CBT, name_buttons, NULL, GetCurrentThreadId());
    int answer = MessageBoxW(window, text, L"Unsaved changes", MB_YESNOCANCEL | MB_ICONWARNING);
    if (guard.labels) UnhookWindowsHookEx(guard.labels);
    guard.labels = NULL;
    if (answer != IDYES) { free(project); return answer == IDNO; }
    WCHAR *path = calloc(PATH_SIZE, sizeof(WCHAR));
    int chosen = path && project ? choose(1, window, path) : -1;
    BOOL saved = chosen == 1 && write_project(path, project, size);
    free(path);
    free(project);
    if (!saved && chosen) MessageBoxW(window, chosen == -2 ? L"Use the .halcyon extension. Studio is still open." :
        L"The project could not be saved. Studio is still open.", L"Not saved", MB_OK | MB_ICONERROR);
    return saved ? 2 : 0;
}

static LRESULT CALLBACK guarded(HWND window, UINT message, WPARAM w, LPARAM l) {
    WNDPROC next = guard.next;
    if (message == WM_CLOSE && guard.project) {
        if (guard.asking) return 0;
        guard.asking = TRUE;
        BOOL close = may_discard(window, L"closing") != 0;
        guard.asking = FALSE;
        if (!close) return 0;
    }
    return CallWindowProcW(next, window, message, w, l);
}

static BOOL CALLBACK find_window(HWND window, LPARAM unused) {
    (void)unused;
    if (!IsWindowVisible(window) || GetWindow(window, GW_OWNER)) return TRUE;
    guard.window = window;
    return FALSE;
}

// Ask before opening another file. Same results as may_discard.
int studio_may_open(void) {
    if (!guard.project) return 1;
    if (guard.asking) return 0;
    guard.asking = TRUE;
    int result = may_discard(guard.window, L"opening another file");
    guard.asking = FALSE;
    return result;
}

// Replaces the project offered when the window closes. An empty project means nothing is unsaved.
int studio_guard_close(const unsigned char *project, size_t size, const unsigned char *names, size_t length) {
    if (size > MAXDWORD || length > 60) return -1;
    unsigned char *copy = NULL;
    WCHAR wide[64] = {0};
    if (size) {
        if (!guard.window) {
            EnumThreadWindows(GetCurrentThreadId(), find_window, 0);
            if (!guard.window) return -1;
            guard.next = (WNDPROC)GetWindowLongPtrW(guard.window, GWLP_WNDPROC);
            if (!guard.next || !SetWindowLongPtrW(guard.window, GWLP_WNDPROC, (LONG_PTR)guarded)) { guard.window = NULL; return -1; }
        }
        if (length && !MultiByteToWideChar(CP_UTF8, 0, (const char *)names, (int)length, wide, 63)) return -1;
        copy = malloc(size);
        if (!copy) return -1;
        memcpy(copy, project, size);
    }
    free(guard.project);
    guard.project = copy;
    guard.size = size;
    memcpy(guard.names, wide, sizeof(wide));
    return 0;
}

// Installs or updates Halcyon Studio for the current user. Every installed file is carried inside.
// /quiet skips the questions. /name "Other name" installs a separate copy for testing.
// Exits with 0 when installed, 1 after a failure and 2 when cancelled.
#define UNICODE
#include <windows.h>
#include <shellapi.h>
#include <shlobj.h>
#include <shobjidl.h>
#include <stdio.h>

#define APP L"Halcyon Studio.exe"
#define WIDE2(x) L##x
#define WIDE(x) WIDE2(x)
static const struct { int id; const WCHAR *name; } FILES[] = {  // Matches setup.rc.
    {10, APP}, {11, L"vcruntime140.dll"}, {12, L"uninstall.ps1"}, {13, L"version.txt"}, {14, L"Studio LICENSE"},
    {15, L"Blood LICENSE"}, {16, L"Blood THIRD-PARTY-NOTICES.md"}, {17, L"Blood UNICODE-LICENSE.txt"},
};
#define COUNT (sizeof(FILES) / sizeof(FILES[0]))
static WCHAR name[80] = L"Halcyon Studio", target[MAX_PATH];
static BOOL quiet;

static int ask(const WCHAR *text, UINT flags) {
    if (quiet) return IDCANCEL;
    return MessageBoxW(NULL, text, L"Halcyon Studio Setup", flags | MB_SETFOREGROUND);
}

static BOOL path(WCHAR *out, const WCHAR *file, const WCHAR *suffix) {
    return swprintf_s(out, MAX_PATH, L"%ls\\%ls%ls", target, file, suffix) > 0;
}

// Windows refuses write access to a program while it runs.
static BOOL app_open(void) {
    WCHAR exe[MAX_PATH];
    path(exe, APP, L"");
    HANDLE file = CreateFileW(exe, GENERIC_WRITE, 0, NULL, OPEN_EXISTING, 0, NULL);
    if (file == INVALID_HANDLE_VALUE) return GetLastError() == ERROR_SHARING_VIOLATION;
    CloseHandle(file);
    return FALSE;
}

static BOOL write_part(int id, const WCHAR *file, DWORD *total) {
    WCHAR part[MAX_PATH];
    HRSRC found = FindResourceW(NULL, MAKEINTRESOURCEW(id), RT_RCDATA);
    HGLOBAL loaded = found ? LoadResource(NULL, found) : NULL;
    if (!loaded || !path(part, file, L".new")) return FALSE;
    DWORD size = SizeofResource(NULL, found), wrote = 0;
    HANDLE out = CreateFileW(part, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
    if (out == INVALID_HANDLE_VALUE) return FALSE;
    BOOL ok = WriteFile(out, LockResource(loaded), size, &wrote, NULL) && wrote == size && FlushFileBuffers(out);
    if (!CloseHandle(out)) ok = FALSE;
    *total += size;
    return ok;
}

// Write everything before replacing anything, so a full disk leaves the old version working.
static BOOL copy_files(DWORD *total) {
    WCHAR part[MAX_PATH], file[MAX_PATH];
    BOOL ok = TRUE;
    for (size_t i = 0; ok && i < COUNT; i++) ok = write_part(FILES[i].id, FILES[i].name, total);
    for (size_t i = 0; ok && i < COUNT; i++)
        ok = path(part, FILES[i].name, L".new") && path(file, FILES[i].name, L"") && MoveFileExW(part, file, MOVEFILE_REPLACE_EXISTING);
    DWORD error = GetLastError();
    if (!ok) for (size_t i = 0; i < COUNT; i++) if (path(part, FILES[i].name, L".new")) DeleteFileW(part);
    SetLastError(error);
    return ok;
}

static BOOL add_shortcut(const WCHAR *exe) {
    WCHAR *programs = NULL, *documents = NULL, link[MAX_PATH];
    IShellLinkW *shortcut = NULL;
    IPersistFile *file = NULL;
    BOOL ok = SUCCEEDED(SHGetKnownFolderPath(&FOLDERID_Programs, 0, NULL, &programs)) &&
        swprintf_s(link, MAX_PATH, L"%ls\\%ls.lnk", programs, name) > 0 &&
        SUCCEEDED(CoCreateInstance(&CLSID_ShellLink, NULL, CLSCTX_INPROC_SERVER, &IID_IShellLinkW, (void **)&shortcut)) &&
        SUCCEEDED(shortcut->lpVtbl->SetPath(shortcut, exe));
    if (ok && SUCCEEDED(SHGetKnownFolderPath(&FOLDERID_Documents, 0, NULL, &documents)))
        shortcut->lpVtbl->SetWorkingDirectory(shortcut, documents);
    ok = ok && SUCCEEDED(shortcut->lpVtbl->QueryInterface(shortcut, &IID_IPersistFile, (void **)&file)) &&
        SUCCEEDED(file->lpVtbl->Save(file, link, TRUE));
    if (file) file->lpVtbl->Release(file);
    if (shortcut) shortcut->lpVtbl->Release(shortcut);
    CoTaskMemFree(programs);
    CoTaskMemFree(documents);
    return ok;
}

static BOOL add_uninstaller(const WCHAR *exe, DWORD total) {
    WCHAR key[200], remove[2 * MAX_PATH], silent[2 * MAX_PATH];
    swprintf_s(key, 200, L"Software\\Microsoft\\Windows\\CurrentVersion\\Uninstall\\%ls", name);
    swprintf_s(remove, 2 * MAX_PATH, L"powershell.exe -NoProfile -ExecutionPolicy Bypass -WindowStyle Hidden -File \"%ls\\uninstall.ps1\"", target);
    swprintf_s(silent, 2 * MAX_PATH, L"%ls -Quiet", remove);
    const WCHAR *text[][2] = {
        {L"DisplayName", name}, {L"DisplayVersion", WIDE(VERSION)}, {L"DisplayIcon", exe},
        {L"InstallLocation", target}, {L"UninstallString", remove}, {L"QuietUninstallString", silent},
    };
    HKEY h;
    if (RegCreateKeyExW(HKEY_CURRENT_USER, key, 0, NULL, 0, KEY_SET_VALUE, NULL, &h, NULL)) return FALSE;
    BOOL ok = TRUE;
    for (int i = 0; i < 6; i++)
        if (RegSetValueExW(h, text[i][0], 0, REG_SZ, (const BYTE *)text[i][1], (DWORD)((wcslen(text[i][1]) + 1) * sizeof(WCHAR)))) ok = FALSE;
    DWORD one = 1, kilobytes = total / 1024;
    if (RegSetValueExW(h, L"NoModify", 0, REG_DWORD, (BYTE *)&one, 4) || RegSetValueExW(h, L"NoRepair", 0, REG_DWORD, (BYTE *)&one, 4) ||
        RegSetValueExW(h, L"EstimatedSize", 0, REG_DWORD, (BYTE *)&kilobytes, 4)) ok = FALSE;
    RegCloseKey(h);
    return ok;
}

static int fail(const WCHAR *what) {
    WCHAR text[400];
    swprintf_s(text, 400, L"%ls (Windows error %lu).\n\nYour saved files and the keyboard have not changed.", what, GetLastError());
    ask(text, MB_OK | MB_ICONERROR);
    return 1;
}

int WINAPI wWinMain(HINSTANCE app, HINSTANCE previous, PWSTR line, int show) {
    (void)app; (void)previous; (void)line; (void)show;
    int count = 0;
    WCHAR **args = CommandLineToArgvW(GetCommandLineW(), &count);
    for (int i = 1; args && i < count; i++) {
        if (!_wcsicmp(args[i], L"/quiet")) quiet = TRUE;
        else if (!_wcsicmp(args[i], L"/name") && i + 1 < count && args[i + 1][0] && wcslen(args[i + 1]) < 80 && !wcspbrk(args[i + 1], L"\\/:*?\"<>|.")) wcscpy_s(name, 80, args[++i]);
        else return 1;
    }
    LocalFree(args);

    WCHAR *local = NULL, exe[MAX_PATH];
    if (FAILED(CoInitializeEx(NULL, COINIT_APARTMENTTHREADED)) || FAILED(SHGetKnownFolderPath(&FOLDERID_LocalAppData, 0, NULL, &local)) ||
        swprintf_s(target, MAX_PATH - 40, L"%ls\\Programs\\%ls", local, name) < 0) return fail(L"Setup could not find your app folder");
    CoTaskMemFree(local);
    path(exe, APP, L"");

    if (!quiet && ask(GetFileAttributesW(exe) == INVALID_FILE_ATTRIBUTES ?
            L"Install Halcyon Studio " WIDE(VERSION) L"?\n\nIt is installed for your Windows account only." :
            L"Update Halcyon Studio to version " WIDE(VERSION) L"?\n\nYour saved files and the keyboard will not change.",
            MB_OKCANCEL | MB_ICONQUESTION) != IDOK) return 2;
    while (app_open())
        if (ask(L"Halcyon Studio is open.\n\nSave your work, close it and choose Retry.", MB_RETRYCANCEL | MB_ICONWARNING) != IDRETRY) return quiet ? 1 : 2;

    DWORD total = 0;
    int made = SHCreateDirectoryExW(NULL, target, NULL);
    if (made && made != ERROR_ALREADY_EXISTS && made != ERROR_FILE_EXISTS) { SetLastError(made); return fail(L"Setup could not create the app folder"); }
    if (!copy_files(&total)) return fail(L"Setup could not copy the app");
    if (!add_shortcut(exe) || !add_uninstaller(exe, total)) return fail(L"The app was copied, but setup could not add it to the Start menu or Installed apps");

    if (ask(L"Halcyon Studio " WIDE(VERSION) L" is installed. You can find it in the Start menu.\n\nOpen it now?", MB_YESNO | MB_ICONINFORMATION) == IDYES)
        ShellExecuteW(NULL, L"open", exe, NULL, NULL, SW_SHOWNORMAL);
    return 0;
}

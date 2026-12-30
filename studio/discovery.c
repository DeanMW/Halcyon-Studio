// Normal discovery is metadata only. The explicit inspector uses fixed getter reports.
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <hidsdi.h>
#include <cfgmgr32.h>
#include <stdlib.h>
#include <shlwapi.h>

// Count matching collections. A failed scan must not look like a disconnected board.
static int scan(WCHAR **selected) {
    GUID hid;
    HidD_GetHidGuid(&hid);
    ULONG chars = 0;
    if (CM_Get_Device_Interface_List_SizeW(&chars, &hid, NULL,
            CM_GET_DEVICE_INTERFACE_LIST_PRESENT) != CR_SUCCESS || !chars) return -1;
    WCHAR *paths = calloc(chars, sizeof(WCHAR));
    if (!paths) return -1;
    int count = 0;
    if (CM_Get_Device_Interface_ListW(&hid, NULL, paths, chars,
            CM_GET_DEVICE_INTERFACE_LIST_PRESENT) != CR_SUCCESS) {
        free(paths);
        return -1;
    }
    for (WCHAR *p = paths; *p; p += wcslen(p) + 1) {
        if (!StrStrIW(p, L"vid_8d1d&pid_ea1d")) continue;
        HANDLE dev = CreateFileW(p, 0, FILE_SHARE_READ | FILE_SHARE_WRITE,
                                 NULL, OPEN_EXISTING, 0, NULL);
        if (dev == INVALID_HANDLE_VALUE) { count = -1; break; }
        HIDD_ATTRIBUTES attr = { .Size = sizeof(attr) };
        PHIDP_PREPARSED_DATA data = NULL;
        HIDP_CAPS caps;
        if (!HidD_GetAttributes(dev, &attr) || !HidD_GetPreparsedData(dev, &data) ||
            HidP_GetCaps(data, &caps) != HIDP_STATUS_SUCCESS) {
            count = -1;
        } else if (attr.VendorID == 0x8d1d && attr.ProductID == 0xea1d &&
                   caps.UsagePage == 0xff60 && caps.Usage == 0x61) {
            // Windows counts the report ID prefix even for unnumbered reports.
            if (caps.InputReportByteLength != 33 || caps.OutputReportByteLength != 33)
                count = -2;
            else {
                ++count;
                if (selected && count == 1) *selected = _wcsdup(p);
            }
        }
        if (data) HidD_FreePreparsedData(data);
        CloseHandle(dev);
        if (count < 0) break;
    }
    free(paths);
    return count;
}
int studio_scan_hid(void) { return scan(NULL); }

// Finish or cancel every pending request before releasing its buffers.
static BOOL transfer(HANDLE dev, BOOL send, BYTE report[33]) {
    OVERLAPPED op = {0};
    op.hEvent = CreateEventW(NULL, TRUE, FALSE, NULL);
    if (!op.hEvent) return FALSE;
    DWORD size = 0;
    BOOL ok = send ? WriteFile(dev, report, 33, &size, &op)
                   : ReadFile(dev, report, 33, &size, &op);
    if (!ok && GetLastError() == ERROR_IO_PENDING) {
        if (WaitForSingleObject(op.hEvent, 500) == WAIT_OBJECT_0) {
            ok = GetOverlappedResult(dev, &op, &size, FALSE);
        } else {
            CancelIoEx(dev, &op);
            GetOverlappedResult(dev, &op, &size, TRUE);
        }
    }
    CloseHandle(op.hEvent);
    return ok && size == 33;
}

static BOOL query(HANDLE dev, BYTE cmd, BYTE sub, BYTE index, BYTE *reply) {
    BYTE report[33] = {0, cmd, sub, index};
    if (!transfer(dev, TRUE, report) || !transfer(dev, FALSE, report) || report[0]) return FALSE;
    memcpy(reply, report + 1, 32);
    return TRUE;
}

// No caller-supplied commands. Only Vial ID, layer count and VialRGB getters.
// Copy protocol fields only, excluding the keyboard UID.
int studio_inspect(BYTE *out, size_t len) {
    if (len != 8 && len != 8 + 5 * 128) return -1;
    WCHAR *path = NULL;
    int count = scan(&path);
    if (count != 1 || !path) { free(path); return -1; }
    HANDLE dev = CreateFileW(path, GENERIC_READ | GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE,
                             NULL, OPEN_EXISTING, FILE_FLAG_OVERLAPPED, NULL);
    free(path);
    if (dev == INVALID_HANDLE_VALUE) return -1;
    int result = -2;
    BYTE r[32];
    memset(out, 0, len);
    if (!query(dev, 0xfe, 0, 0, r)) goto done;
    if (r[0] != 6 || r[1] || r[2] || r[3]) { result = -3; goto done; }
    out[0] = r[0];
    out[1] = r[12] & 1;
    if (!query(dev, 0x11, 0, 0, r) || r[0] != 0x11 || !r[1] || r[1] > 32) goto done;
    out[2] = r[1];
    if (out[1]) {
        if (!query(dev, 8, 0x40, 0, r) || r[0] != 8 || r[1] != 0x40) goto done;
        out[3] = r[2];
        out[4] = r[3];
        out[5] = r[4];
        if (r[2] == 1 && !r[3]) {
            if (!query(dev, 8, 0x43, 0, r) || r[0] != 8 || r[1] != 0x43) goto done;
            out[6] = r[2];
            out[7] = r[3];
        }
    }
    // The optional map contains x, y, flags, matrix row and column per LED.
    if (len > 8) {
        unsigned leds = out[6] + 256u * out[7];
        if (!leds || leds > 128) { result = -4; goto done; }
        for (unsigned i = 0; i < leds; ++i) {
            if (!query(dev, 8, 0x44, (BYTE)i, r) || r[0] != 8 || r[1] != 0x44) goto done;
            memcpy(out + 8 + 5 * i, r + 2, 5);
        }
    }
    result = 0;
done:
    CloseHandle(dev);
    return result;
}

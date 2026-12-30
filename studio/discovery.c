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
static int inspect(BYTE *out, size_t len, HANDLE *keep) {
    if (len != 8 && len != 8 + 5 * 128) return -1;
    WCHAR *path = NULL;
    int count = scan(&path);
    if (count != 1 || !path) { free(path); return -1; }
    HANDLE dev = CreateFileW(path, GENERIC_READ | GENERIC_WRITE, keep ? 0 : (FILE_SHARE_READ | FILE_SHARE_WRITE),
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
    if (keep) *keep = dev;
    result = 0;
done:
    if (!keep || result) CloseHandle(dev);
    return result;
}
int studio_inspect(BYTE *out, size_t len) { return inspect(out, len, NULL); }

// Single preview session. The UI starts at most one worker and polls only
// while it runs. The device handle stays pinned from map read through restore.
enum { MAP = 1, FRAME, STOP };
static struct {
    HANDLE thread, dev;
    int job, result;
    BYTE map[648], original[6], frame[204], last[204];
    BOOL changed;
} live;

static BOOL current_mode(BYTE *mode) {
    BYTE r[32];
    if (!query(live.dev, 8, 0x41, 0, r) || r[0] != 8 || r[1] != 0x41) return FALSE;
    memcpy(mode, r + 2, 6);
    return TRUE;
}

// 0x07 is volatile. Never issue the 0x09 save command.
static BOOL set_rgb(BYTE packet[33]) {
    BYTE reply[33];
    return transfer(live.dev, TRUE, packet) && transfer(live.dev, FALSE, reply)
        && !memcmp(packet, reply, 3);
}

static BOOL change_mode(const BYTE *mode) {
    BYTE packet[33] = {0, 7, 0x41}, actual[6];
    memcpy(packet + 3, mode, 6);
    return set_rgb(packet) && current_mode(actual) && !memcmp(mode, actual, 6);
}

static BOOL finish_preview(void) {
    if (!live.dev) return TRUE;
    BOOL ok = !live.changed || change_mode(live.original);
    CloseHandle(live.dev);
    live.dev = NULL;
    live.changed = FALSE;
    return ok;
}

static BOOL send_frame(void) {
    BYTE mode[6];
    if (!current_mode(mode)) return FALSE;
    if (live.changed && (mode[0] != 1 || mode[1])) {
        live.changed = FALSE; // Another configurator took over.
        return FALSE;
    }
    if (!live.changed && memcmp(mode, live.original, 6)) return FALSE;
    for (unsigned i = 0; i < 68;) {
        if (live.map[8 + i*5 + 2] != 4 ||
            (live.changed && !memcmp(live.frame + i*3, live.last + i*3, 3))) {
            ++i;
            continue;
        }
        BYTE packet[33] = {0, 7, 0x42, (BYTE)i, 0, 0};
        while (i < 68 && packet[5] < 9 && live.map[8 + i*5 + 2] == 4) {
            if (live.changed && !memcmp(live.frame + i*3, live.last + i*3, 3)) break;
            memcpy(packet + 6 + packet[5]*3, live.frame + i*3, 3);
            ++packet[5];
            ++i;
        }
        if (!set_rgb(packet)) return FALSE;
    }
    if (!live.changed) {
        BYTE direct[6] = {1, 0, live.original[2], 0, 0, live.map[5]};
        live.changed = TRUE;
        if (!change_mode(direct)) return FALSE;
    }
    memcpy(live.last, live.frame, sizeof live.last);
    return TRUE;
}

static DWORD WINAPI run_preview(void *unused) {
    (void)unused;
    live.result = 0;
    if (live.job == STOP) {
        if (!finish_preview()) live.result = -2;
    } else if (live.job == MAP) {
        BYTE r[32];
        if (inspect(live.map, sizeof live.map, &live.dev) || live.map[6] != 68 ||
            !live.map[5] || !query(live.dev, 8, 0x42, 0, r) ||
            r[0] != 8 || r[1] != 0x42 || r[2] != 1 || r[3] ||
            !current_mode(live.original)) live.result = -1;
        else if (live.original[0] == 1 && !live.original[1]) live.result = -3;
    } else if (!send_frame()) live.result = -1;
    if (live.result && !finish_preview()) live.result = -2;
    return 0;
}

// 0 polls the pending job, 4 joins on window close. No raw command API.
int studio_preview(int job, BYTE *buf, size_t length) {
    if (length != sizeof live.map) return -1;
    if (job == 4 || job == 0) {
        if (live.thread) {
            if (WaitForSingleObject(live.thread, job ? INFINITE : 0) != WAIT_OBJECT_0) return 1;
            CloseHandle(live.thread);
            live.thread = NULL;
        }
        if (job == 4) return finish_preview() ? 0 : -2;
        if (live.job == MAP && !live.result) memcpy(buf, live.map, length);
        return live.result;
    }
    if (live.thread || job < MAP || job > STOP || (job == MAP && live.dev) ||
        (job == FRAME && !live.dev)) return -1;
    if (job == FRAME) {
        memcpy(live.frame, buf, sizeof live.frame);
        for (size_t i = 2; i < sizeof live.frame; i += 3)
            if (live.frame[i] > live.map[5]) live.frame[i] = live.map[5];
    }
    live.job = job;
    live.thread = CreateThread(NULL, 0, run_preview, NULL, 0, NULL);
    if (!live.thread) return finish_preview() ? -1 : -2;
    return 1;
}

// Read five switch rows per half, skipping the module rows in the 12x6 Vial
// matrix. A snapshot is published only after every echoed range is verified.
static struct {
    HANDLE thread;
    BYTE bytes[8 * 2 * 60];
} snapshot;

static DWORD WINAPI read_keys(void *unused) {
    (void)unused;
    HANDLE dev = NULL;
    BYTE info[8];
    if (inspect(info, sizeof info, &dev)) return 1;
    DWORD result = 1;
    if (info[2] != 8) goto done;
    for (unsigned half = 0; half < 16; ++half) {
        for (unsigned off = 0; off < 60; off += 28) {
            unsigned offset = half * 72 + off;
            BYTE n = off == 56 ? 4 : 28;
            BYTE request[33] = {0, 0x12, (BYTE)(offset >> 8), (BYTE)offset, n};
            BYTE reply[33];
            if (!transfer(dev, TRUE, request) || !transfer(dev, FALSE, reply) ||
                memcmp(request, reply, 5)) goto done;
            memcpy(snapshot.bytes + half * 60 + off, reply + 5, n);
        }
    }
    result = 0;
done:
    CloseHandle(dev);
    return result;
}

// Start, poll or join. Only the UI thread owns the thread handle.
int studio_snapshot(int action, BYTE *out, size_t length) {
    if (length != sizeof snapshot.bytes) return -1;
    if (action == 1) {
        if (snapshot.thread || live.thread || live.dev) return -1;
        snapshot.thread = CreateThread(NULL, 0, read_keys, NULL, 0, NULL);
        return snapshot.thread ? 1 : -1;
    }
    if (!snapshot.thread) return -1;
    DWORD wait = WaitForSingleObject(snapshot.thread, action == 2 ? INFINITE : 0);
    if (wait == WAIT_TIMEOUT) return 1;
    DWORD status = 1;
    BOOL ok = wait == WAIT_OBJECT_0 && GetExitCodeThread(snapshot.thread, &status) && !status;
    CloseHandle(snapshot.thread);
    snapshot.thread = NULL;
    if (!ok) return -1;
    memcpy(out, snapshot.bytes, length);
    return 0;
}

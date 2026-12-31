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

static HANDLE open_board(BOOL exclusive) {
    WCHAR *path = NULL;
    HANDLE dev = INVALID_HANDLE_VALUE;
    if (scan(&path) == 1 && path)
        dev = CreateFileW(path, GENERIC_READ | GENERIC_WRITE, exclusive ? 0 : (FILE_SHARE_READ | FILE_SHARE_WRITE),
                          NULL, OPEN_EXISTING, FILE_FLAG_OVERLAPPED, NULL);
    free(path);
    return dev;
}

// No caller-supplied commands. Only Vial ID, layer count and VialRGB getters.
// Copy protocol fields only, excluding the keyboard UID.
static int inspect(BYTE *out, size_t len, HANDLE *keep) {
    if (len != 8 && len != 9 && len != 8 + 5 * 128) return -1;
    HANDLE dev = open_board(keep != NULL);
    if (dev == INVALID_HANDLE_VALUE) return -1;
    int result = -2;
    BYTE r[32];
    memset(out, 0, len);
    if (!query(dev, 0xfe, 0, (len == 9 || (keep && len == 648)) ? 0xa7 : 0, r)) goto done;
    if (r[0] != 6 || r[1] || r[2] || r[3]) { result = -3; goto done; }
    out[0] = r[0];
    out[1] = r[12] & 1;
    // The inspector and per-key preview opt into the Vial ID extension.
    if (len == 9 && !memcmp(r + 13, "HSRG", 4))
        out[8] = r[17] != 1 || r[18] > 1 ? 3 : 1 + r[18];
    if (len == 9 && out[8] == 2 && !memcmp(r + 19, "HSP", 3) && (r[22] == '1' || r[22] == '2')) out[8] = r[22] == '2' ? 5 : 4;
    if (keep && len == 648 && memcmp(r + 13, "HSRG\1\1", 6)) { result = -5; goto done; }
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
    if (len > 9) {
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

enum { DIRECT = 1, SOLID = 2, APPLY = 1, MAP = 2, STOP = 3, FRAME = 5 };
static struct {
    HANDLE thread, dev;
    int job, result;
    BYTE original[6], expected[6], colour[3], limit;
    BYTE map[648], frame[68 * 3];
    BOOL changed, paired;
} live;

static BOOL current_mode(BYTE *mode) {
    BYTE r[32];
    if (!query(live.dev, 8, 0x41, 0, r) || r[0] != 8 || r[1] != 0x41) return FALSE;
    memcpy(mode, r + 2, 6);
    return TRUE;
}

// Volatile set-mode only. Never save to EEPROM.
static BOOL change_mode(const BYTE *mode) {
    BYTE packet[33] = {0, 7, 0x41}, reply[33], actual[6];
    memcpy(packet + 3, mode, 6);
    return transfer(live.dev, TRUE, packet) && transfer(live.dev, FALSE, reply)
        && !memcmp(packet, reply, 3) && current_mode(actual) && !memcmp(mode, actual, 6);
}

static BOOL finish_preview(void) {
    if (!live.dev) return TRUE;
    BOOL ok = !live.changed || change_mode(live.original);
    CloseHandle(live.dev);
    live.dev = NULL;
    live.changed = live.paired = FALSE;
    return ok;
}

static int send_frame(void) {
    BYTE r[32];
    if (!live.dev || !live.paired || !query(live.dev, 0xfe, 0, 0xa7, r) ||
        memcmp(r, "\6\0\0\0", 4) || !(r[12] & 1) || memcmp(r + 13, "HSRG\1\1", 6)) return -5;
    for (unsigned i = 2; i < sizeof live.frame; i += 3)
        if (live.frame[i] > live.limit) return -6;
    // Preload all 68 colours before switching the visible effect.
    for (unsigned i = 0; i < 68; i += 9) {
        BYTE n = 68 - i < 9 ? 68 - i : 9;
        BYTE packet[33] = {0, 7, 0x42, (BYTE)i, 0, n}, reply[33];
        memcpy(packet + 6, live.frame + i * 3, n * 3);
        if (!transfer(live.dev, TRUE, packet) || !transfer(live.dev, FALSE, reply)
            || memcmp(packet, reply, sizeof packet)) return -1;
    }
    if (live.changed) return 0;
    memcpy(live.expected, live.original, 6);
    live.expected[0] = DIRECT;
    live.expected[1] = 0;
    live.changed = TRUE;
    return change_mode(live.expected) ? 0 : -1;
}

static int apply_colour(void) {
    if (live.job == FRAME && !live.dev) return -5;
    if (!live.dev) {
        BYTE *info = live.map, r[32];
        BOOL direct = live.job == MAP;
        int status = inspect(info, direct ? sizeof live.map : 8, &live.dev);
        if (status) return status == -5 ? -5 : -1;
        if (direct && (info[5] != 128 || info[6] != 68 || info[7])) return -6;
        if (info[3] != 1 || info[4] || !info[5] ||
            !query(live.dev, 8, 0x42, 0, r) || r[0] != 8 || r[1] != 0x42) return -1;
        BOOL supported = FALSE;
        for (int i = 2; i < 32; i += 2)
            if (r[i] == (direct ? DIRECT : SOLID) && !r[i+1]) supported = TRUE;
        if (!supported || !current_mode(live.original)) return -1;
        if (live.original[0] == 1 && !live.original[1]) return -3;
        live.limit = info[5];
        if (direct) {
            live.paired = TRUE;
            memcpy(live.expected, live.original, 6);
            return 2;
        }
    } else {
        BYTE actual[6];
        if (!current_mode(actual)) return -1;
        if (memcmp(live.expected, actual, 6)) {
            live.changed = FALSE;
            return -4;
        }
    }
    if (live.job == FRAME) return send_frame();
    BYTE mode[6] = {SOLID, 0, live.original[2], live.colour[0], live.colour[1], live.colour[2]};
    if (mode[5] > live.limit) mode[5] = live.limit;
    live.changed = TRUE;
    if (!change_mode(mode)) return -1;
    memcpy(live.expected, mode, 6);
    return 0;
}

static DWORD WINAPI run_preview(void *unused) {
    (void)unused;
    live.result = live.job == STOP ? 0 : apply_colour();
    if ((live.job == STOP || live.result < 0) && !finish_preview()) live.result = -2;
    return 0;
}

// 0 polls the pending job, 4 joins on window close. No raw command API.
int studio_preview(int job, BYTE *buf, size_t length) {
    if (length != sizeof live.colour && length != sizeof live.map) return -1;
    if (job == 4 || job == 0) {
        if (live.thread) {
            if (WaitForSingleObject(live.thread, job ? INFINITE : 0) != WAIT_OBJECT_0) return 1;
            CloseHandle(live.thread);
            live.thread = NULL;
        }
        if (job == 4) return finish_preview() ? 0 : -2;
        if (live.result == 2 && length == sizeof live.map) memcpy(buf, live.map, length);
        return live.result;
    }
    if (live.thread) return -1;
    if (job == APPLY && !live.paired) memcpy(live.colour, buf, sizeof live.colour);
    else if (job == FRAME && length == sizeof live.map && live.paired) memcpy(live.frame, buf, sizeof live.frame);
    else if (job != STOP && !(job == MAP && !live.dev && length == sizeof live.map)) return -1;
    live.job = job;
    live.thread = CreateThread(NULL, 0, run_preview, NULL, 0, NULL);
    if (!live.thread) return finish_preview() ? -1 : -2;
    return 1;
}

// Vial unlock. Once started the firmware ignores typing until the keys are held
// long enough or USB is unplugged. It has no cancel command.
static struct {
    HANDLE thread;
    volatile LONG stop, left;
    int result;
    // Key test only. One bit per column, held in memory until the test ends.
    BOOL test;
    volatile LONG ready;
    volatile DWORD changed;
    volatile BYTE now[10], seen[10];
} gate;

// 0 unlocked, -1 disconnected or unavailable, -2 unexpected unlock keys, -5 stopped.
static int unlock_board(HANDLE dev) {
    BYTE r[32];
    int status = -1;
    if (!query(dev, 0xfe, 0, 0, r) || memcmp(r, "\6\0\0\0", 4) || !query(dev, 0xfe, 5, 0, r)) goto done;
    status = 0;
    if (r[0] == 1 && !r[1]) goto done;
    // The dialog names 5 and 6. Refuse firmware that expects other keys.
    status = -2;
    if (r[0] || r[1] > 1 || memcmp(r + 2, "\0\5\5\5\xff\xff", 6)) goto done;
    status = -1;
    if (!r[1] && !query(dev, 0xfe, 6, 0, r)) goto done;
    for (;;) {
        // The firmware restarts its countdown when polled within 100 ms.
        Sleep(150);
        if (gate.stop) { status = -5; goto done; }
        if (!query(dev, 0xfe, 7, 0, r) || r[0] > 1 || r[1] > 1) goto done;
        if (r[0]) break;
        if (!r[1]) goto done;
        gate.left = r[2];
    }
    if (query(dev, 0xfe, 5, 0, r) && r[0] == 1 && !r[1]) status = 0;
done:
    return status;
}

// Read switch positions until stopped, then lock the keyboard. 2 means still unlocked.
static int watch_keys(HANDLE dev) {
    BYTE r[32];
    int status = 0;
    while (!gate.stop) {
        if (!query(dev, 2, 3, 0, r) || r[0] != 2 || r[1] != 3) { status = -1; break; }
        // Two bytes per row, high columns first. Column 6 is the first module button.
        for (int row = 0; row < 10; ++row) {
            BYTE bits = r[3 + 2 * row] & 0x7f;
            if (bits != gate.now[row]) gate.changed = GetTickCount();
            gate.now[row] = bits;
            gate.seen[row] |= bits;
        }
        gate.ready = 1;
        Sleep(10);
    }
    if ((!query(dev, 0xfe, 8, 0, r) || !query(dev, 0xfe, 5, 0, r) || r[0]) && !status) status = 2;
    return status;
}

static int gate_job(void) {
    HANDLE dev = open_board(TRUE);
    if (dev == INVALID_HANDLE_VALUE) return -1;
    BYTE r[32];
    int status = -3;
    // The matrix shape is known only for the sync builds.
    if (!gate.test || (query(dev, 0xfe, 0, 0xa7, r) && !memcmp(r + 13, "HSRG\1", 5))) {
        status = unlock_board(dev);
        if (!status && gate.test) status = watch_keys(dev);
    }
    CloseHandle(dev);
    return status;
}

static DWORD WINAPI run_unlock(void *unused) {
    (void)unused;
    gate.result = gate_job();
    return 0;
}

static int start_gate(BOOL test) {
    if (gate.thread || live.thread || live.dev) return -1;
    gate.stop = gate.left = gate.ready = 0;
    gate.test = test;
    for (int i = 0; i < 10; ++i) gate.now[i] = gate.seen[i] = 0;
    gate.thread = CreateThread(NULL, 0, run_unlock, NULL, 0, NULL);
    return gate.thread ? 1 : -1;
}

// 0 poll, 1 start, 2 stop either job on exit. Polling reports the remaining countdown.
int studio_unlock(int action, BYTE *left, size_t length) {
    if (length != 1 || action < 0 || action > 2) return -1;
    if (action == 1) return start_gate(FALSE);
    if (!gate.thread) return action == 2 ? 0 : -1;
    if (action == 2) gate.stop = 1;
    DWORD wait = WaitForSingleObject(gate.thread, action ? INFINITE : 0);
    *left = (BYTE)gate.left;
    if (wait == WAIT_TIMEOUT) return 1;
    CloseHandle(gate.thread);
    gate.thread = NULL;
    return wait == WAIT_OBJECT_0 ? gate.result : -1;
}

// 0 poll, 1 start, 2 request stop. Byte 0 is the countdown or 255 once testing,
// followed by ten rows held now and ten rows seen.
int studio_test_keys(int action, BYTE *out, size_t length) {
    if (length != 21 || action < 0 || action > 2) return -1;
    if (action == 1) return start_gate(TRUE);
    if (!gate.thread || !gate.test) return -1;
    // Keys under test still type. Ignore a stop that Enter or Space could have pressed.
    if (action == 2 && gate.ready && GetTickCount() - gate.changed >= 500) gate.stop = 1;
    out[0] = gate.ready ? 255 : (BYTE)gate.left;
    for (int i = 0; i < 10; ++i) {
        out[1 + i] = gate.now[i];
        out[11 + i] = gate.seen[i];
    }
    BYTE left;
    return studio_unlock(0, &left, 1);
}

// The first 648 bytes are Studio's validated LED map. Next come the version 1 record, a flag saying
// that record is exact, then two finished HSV frames for version 2 firmware.
enum { LIGHT_OLD = 648, LIGHT_EXACT = LIGHT_OLD + 69, LIGHT_FRAMES, LIGHT_SIZE = LIGHT_FRAMES + 2 * 68 * 3 };
int studio_onboard(int save, BYTE *buf, size_t length) {
    if (length != LIGHT_SIZE || (save != 0 && save != 1)) return -1;
    BYTE map[648], id[32];
    HANDLE dev = NULL;
    if (inspect(map, sizeof map, &dev)) return -1;
    int result = -2;
    BOOL relock = FALSE;
    if (memcmp(map, buf, sizeof map) || map[2] != 8 || map[3] != 1 || map[4] ||
        map[5] != 128 || map[6] != 68 || map[7] ||
        !query(dev, 0xfe, 0, 0xa7, id) || memcmp(id+13, "HSRG\1\1HSP", 9)) goto done;
    BYTE version = id[22] - '0';
    if (version != 1 && version != 2) goto done;
    if (version == 1 && !buf[LIGHT_EXACT]) { result = -7; goto done; }
    BYTE profile[18 * 23] = {0};
    int pieces = version == 1 ? 3 : 18;
    if (version == 1) memcpy(profile, buf + LIGHT_OLD, 69);
    else memcpy(profile, buf + LIGHT_FRAMES, LIGHT_SIZE - LIGHT_FRAMES);
    if (save && (!query(dev, 0xfe, 5, 0, id) || id[0] != 1 || id[1])) {
        result = -3;
        goto done;
    }
    relock = save;
    result = -4;
    for (int step = save ? 0 : pieces + 1; step < 2 * pieces + 1; ++step) {
        BYTE op = step < pieces ? 1 : step == pieces ? 2 : 0;
        BYTE piece = step < pieces ? step : step == pieces ? 0 : step - pieces - 1;
        BYTE req[33] = {0, 0xfe, 0x53, 'H', 'S', version, op, piece}, reply[33];
        BYTE *chunk = profile + 23 * piece;
        if (op == 1) memcpy(req + 10, chunk, 23);
        if (op == 2) {
            unsigned crc = ~0u;
            for (int i = 0; i < pieces * 23; ++i) {
                crc ^= profile[i];
                for (int bit = 0; bit < 8; ++bit) crc = (crc >> 1) ^ ((crc & 1) ? 0xedb88320u : 0);
            }
            crc = ~crc;
            memcpy(req + 10, &crc, 4);
        }
        if (!transfer(dev, TRUE, req) || !transfer(dev, FALSE, reply) || memcmp(req, reply, 8)) goto done;
        if (reply[8] != 1) { if (!op && !save) result = -5; goto done; }
        if (!op && memcmp(reply + 10, chunk, 23)) { result = -6; goto done; }
    }
    result = 0;
done:
    // Lock again after any save attempt. 2 means saved but still unlocked.
    if (relock && (!query(dev, 0xfe, 8, 0, id) || !query(dev, 0xfe, 5, 0, id) || id[0]) && !result) result = 2;
    CloseHandle(dev);
    return result;
}

// Read five switch rows per half, skipping module rows or columns in the Vial
// matrix. A snapshot is published only after every echoed range is verified.
static struct {
    HANDLE thread;
    BYTE bytes[8 * 2 * 60 + 8 * 3 * 2];
} snapshot;

// Ten normalized rows per layer, then the right encoder module's
// anticlockwise, clockwise and press bindings per layer.
enum { MAIN_BYTES = 8 * 2 * 60, KEY_BYTES = MAIN_BYTES + 8 * 3 * 2 };
static BOOL read_bindings(HANDLE dev, const BYTE *info, BYTE *out) {
    if (info[2] != 8 || info[8] == 3) return FALSE;
    // Stock 12x6 has a module row per half. Sync v1 uses five extra
    // columns per row (10x11). Normalize both to ten rows of six keys.
    for (unsigned row = 0; row < 80; ++row) {
        unsigned offset = info[8] ? row * 22 : (row + row / 5) * 12;
        BYTE n = 12;
        BYTE request[33] = {0, 0x12, (BYTE)(offset >> 8), (BYTE)offset, n};
        BYTE reply[33];
        if (!transfer(dev, TRUE, request) || !transfer(dev, FALSE, reply) ||
            memcmp(request, reply, 5)) return FALSE;
        memcpy(out + row * 12, reply + 5, n);
    }
    // Encoder addresses are confirmed only for the 10x11 sync builds.
    memset(out + MAIN_BYTES, 0xff, KEY_BYTES - MAIN_BYTES);
    if (!info[8]) return TRUE;
    for (BYTE layer = 0; layer < 8; ++layer) {
        BYTE *cell = out + MAIN_BYTES + layer * 6, reply[33];
        // Bytes past the four returned values are echoed. Tag them to catch stale replies.
        BYTE turn[33] = {0, 0xfe, 3, layer, 3, 0, 0x5a, layer};
        if (!transfer(dev, TRUE, turn) || !transfer(dev, FALSE, reply) || reply[0] ||
            memcmp(turn + 5, reply + 5, 28)) return FALSE;
        memcpy(cell, reply + 1, 4);
        BYTE press[33] = {0, 4, layer, 5, 6};
        if (!transfer(dev, TRUE, press) || !transfer(dev, FALSE, reply) ||
            memcmp(press, reply, 5)) return FALSE;
        memcpy(cell + 4, reply + 5, 2);
    }
    return TRUE;
}

static DWORD WINAPI read_keys(void *unused) {
    (void)unused;
    HANDLE dev = NULL;
    BYTE info[9];
    if (inspect(info, sizeof info, &dev)) return 1;
    BOOL ok = read_bindings(dev, info, snapshot.bytes);
    CloseHandle(dev);
    return ok ? 0 : 1;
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

// Persistent key and right encoder writes. The packet holds the bindings shown
// for confirmation, then the requested bindings. Other cells are never addressed.
static struct {
    HANDLE thread;
    BYTE before[KEY_BYTES], after[KEY_BYTES];
    int result;
} writer;

static BOOL write_binding(HANDLE dev, const BYTE *info, unsigned cell, const BYTE *code) {
    unsigned row = cell / 6 % 10;
    BYTE req[33] = {0, 5, (BYTE)(cell / 60), (BYTE)(info[8] ? row : row + row / 5),
                    (BYTE)(cell % 6), code[0], code[1]}, reply[33];
    if (cell >= MAIN_BYTES / 2) {
        if (!info[8]) return FALSE;
        unsigned knob = cell - MAIN_BYTES / 2;
        BYTE layer = (BYTE)(knob / 3), action = (BYTE)(knob % 3);
        BYTE turn[8] = {0, 0xfe, 4, layer, 3, action, code[0], code[1]};
        BYTE press[8] = {0, 5, layer, 5, 6, code[0], code[1]};
        memcpy(req, action == 2 ? press : turn, 8);
    }
    return transfer(dev, TRUE, req) && transfer(dev, FALSE, reply) && !memcmp(req, reply, 8);
}

// 0 verified, -1 unavailable, -2 changed since comparison, -3 failed and
// restored, -4 failed with unverified bindings. -1 and -2 write nothing.
static int write_bindings(void) {
    HANDLE dev = NULL;
    BYTE info[9], now[KEY_BYTES];
    if (inspect(info, sizeof info, &dev)) return -1;
    int status = -1;
    if (!read_bindings(dev, info, now)) goto done;
    status = -2;
    if (memcmp(now, writer.before, sizeof now)) goto done;
    if (!info[8] && memcmp(writer.before + MAIN_BYTES, writer.after + MAIN_BYTES, KEY_BYTES - MAIN_BYTES)) {
        status = -1;
        goto done;
    }
    unsigned tried = 0;
    BOOL ok = TRUE;
    for (; ok && tried < KEY_BYTES / 2; ++tried)
        if (memcmp(writer.before + tried * 2, writer.after + tried * 2, 2))
            ok = write_binding(dev, info, tried, writer.after + tried * 2);
    status = 0;
    if (ok && read_bindings(dev, info, now) && !memcmp(now, writer.after, sizeof now)) goto done;
    // Reopen to discard late replies. Restore every attempted cell and verify.
    status = -4;
    CloseHandle(dev);
    dev = NULL;
    if (inspect(info, sizeof info, &dev)) return status;
    ok = TRUE;
    for (unsigned i = 0; ok && i < tried; ++i)
        if (memcmp(writer.before + i * 2, writer.after + i * 2, 2))
            ok = write_binding(dev, info, i, writer.before + i * 2);
    if (ok && read_bindings(dev, info, now) && !memcmp(now, writer.before, sizeof now)) status = -3;
done:
    CloseHandle(dev);
    return status;
}

static DWORD WINAPI run_writer(void *unused) {
    (void)unused;
    writer.result = write_bindings();
    return 0;
}

// 0 poll, 1 start, 2 wait on exit.
int studio_write_keys(int action, const BYTE *buf, size_t length) {
    if (length != 2 * KEY_BYTES || action < 0 || action > 2) return -1;
    if (action == 1) {
        if (writer.thread || snapshot.thread || live.thread || live.dev) return -1;
        memcpy(writer.before, buf, KEY_BYTES);
        memcpy(writer.after, buf + KEY_BYTES, KEY_BYTES);
        writer.thread = CreateThread(NULL, 0, run_writer, NULL, 0, NULL);
        return writer.thread ? 1 : -1;
    }
    if (!writer.thread) return action == 2 ? 0 : -1;
    DWORD wait = WaitForSingleObject(writer.thread, action ? INFINITE : 0);
    if (wait == WAIT_TIMEOUT) return 1;
    CloseHandle(writer.thread);
    writer.thread = NULL;
    return wait == WAIT_OBJECT_0 ? writer.result : -4;
}

// Input: 25 bytes of four-ink cells, a flag saying they are exact, then 99 HSV cells.
// Showing it is temporary. Saving also keeps it for startup and locks the keyboard again.
static int send_art(const BYTE *pixels, BOOL save) {
    HANDLE dev = NULL;
    BYTE info[9], id[32];
    if (inspect(info, sizeof info, &dev)) return -1;
    int status = -2;
    if (!query(dev, 0xfe, 0, 0xa7, id) || memcmp(id+23, "HSA", 3) || id[26] < '1' || id[26] > '3') goto done;
    BOOL colour = id[26] != '1', relock = FALSE;
    if (save && id[26] != '3') { status = -8; goto done; }
    if (!colour && !pixels[25]) { status = -7; goto done; }
    if (save) {
        BYTE lock[32];
        if (!query(dev, 0xfe, 5, 0, lock) || lock[0] != 1 || lock[1]) { status = -3; goto done; }
        relock = TRUE;
    }
    status = -4;
    BYTE cells[13 * 24] = {0};
    if (colour) memcpy(cells, pixels + 26, 99 * 3);
    // Full colour stages 13 pieces, shows them, then reads 13 back. Saving keeps the shown
    // drawing and reads that copy too. Four inks use one report each way.
    for (int step = 0; step < (save ? 41 : colour ? 27 : 2); ++step) {
        BYTE op = !step, piece = 0;
        if (colour) {
            int phase = step / 14;
            op = step == 13 ? 2 : step == 27 ? 3 : phase == 0 ? 1 : phase == 1 ? 0 : 4;
            piece = op == 2 || op == 3 ? 0 : phase == 0 ? step : step - 14 * phase;
        }
        BYTE req[33] = {0, 0xfe, 0x54, 'H','S','A', id[26], op}, reply[33];
        const BYTE *data = colour ? cells + piece * 24 : pixels;
        int at = colour ? 9 : 8, size = 33 - at;
        if (colour) req[8] = piece;
        if (op == 1) memcpy(req+at, data, size);
        if (!transfer(dev, TRUE, req) || !transfer(dev, FALSE, reply) || memcmp(req, reply, 7) ||
            reply[7] != (op | 0x80) || (colour && reply[8] != piece) || (op != 2 && op != 3 && memcmp(reply+at, data, size))) goto done;
    }
    status = 0;
done:
    // 2 means saved but still unlocked.
    if (relock && (!query(dev, 0xfe, 8, 0, id) || !query(dev, 0xfe, 5, 0, id) || id[0]) && !status) status = 2;
    CloseHandle(dev);
    return status;
}

// GUI lighting transfer. Keep the validated packet across the confirmation
// screen. Each operation opens its own handle and checks the map again.
static struct {
    HANDLE thread;
    BYTE bytes[LIGHT_SIZE];
    int action, result;
    BOOL can_save;
} lighting;

static DWORD WINAPI run_lighting(void *unused) {
    (void)unused;
    if (lighting.action == 5 || lighting.action == 6)
        lighting.result = send_art(lighting.bytes, lighting.action == 6);
    else if (lighting.action == 1)
        lighting.result = studio_inspect(lighting.bytes, 648);
    else
        lighting.result = studio_onboard(lighting.action == 3, lighting.bytes, sizeof lighting.bytes);
    return 0;
}

// 0 poll, 1 read LED map, 2 compare, 3 save, 4 wait on exit, 5 show artwork, 6 show and keep it.
int studio_lighting(int action, BYTE *buf, size_t length) {
    if (length != sizeof lighting.bytes || action < 0 || action > 6) return -1;
    if (!action || action == 4) {
        if (action == 4) lighting.can_save = FALSE;
        if (!lighting.thread) return action == 4 ? 0 : -1;
        DWORD wait = WaitForSingleObject(lighting.thread, action ? INFINITE : 0);
        if (wait == WAIT_TIMEOUT) return 1;
        CloseHandle(lighting.thread);
        lighting.thread = NULL;
        if (wait != WAIT_OBJECT_0) return -1;
        if (lighting.action == 1 && !lighting.result) memcpy(buf, lighting.bytes, 648);
        lighting.can_save = !action && lighting.action == 2 && (lighting.result == -5 || lighting.result == -6);
        return lighting.result;
    }
    if (lighting.thread || snapshot.thread || live.thread || live.dev) return -1;
    if (action == 3 && !lighting.can_save) return -1;
    lighting.can_save = FALSE;
    if (action >= 5) memcpy(lighting.bytes, buf, 26 + 99 * 3);
    if (action == 2) memcpy(lighting.bytes, buf, length);
    lighting.action = action;
    lighting.thread = CreateThread(NULL, 0, run_lighting, NULL, 0, NULL);
    return lighting.thread ? 1 : -1;
}

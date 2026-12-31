#!/usr/bin/env bash
# Run the real unlock worker against the firmware's countdown rules. No HID access.
set -euo pipefail
root=$(cd "$(dirname "$0")/.." && pwd)
work=$(mktemp -d)
trap 'rm -f "$work/test.c" "$work/test"; rmdir "$work"' EXIT
cat > "$work/test.c" <<'EOC'
#include <assert.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>
typedef unsigned char BYTE;
typedef unsigned DWORD;
typedef int BOOL, LONG;
typedef void *HANDLE;
#define TRUE 1
#define FALSE 0
#define WINAPI
#define INFINITE 0xffffffffu
#define WAIT_TIMEOUT 258
#define WAIT_OBJECT_0 0
#define INVALID_HANDLE_VALUE ((void*)-1)
static int opened, starts, polls, hold_from, slip_at, unplug_at, stop_at, counter;
static unsigned now, stamp;
static DWORD wait_result;
static bool present, unlocked, progress, other_keys, sync, lock_stuck;
static int reads, read_stop, read_unplug;
#define CloseHandle(x) ((x) == (void*)2 ? (void)--opened : (void)0)
#define WaitForSingleObject(h,ms) wait_result
#define CreateThread(a,b,fn,c,d,e) (fn(NULL), (void*)1)
static struct { HANDLE thread, dev; } live;
static void Sleep(unsigned ms) { now += ms; }
#define GetTickCount() now
static HANDLE open_board(BOOL exclusive) {
    assert(exclusive && !opened);
    if (!present) return INVALID_HANDLE_VALUE;
    ++opened;
    return (void*)2;
}
static void request_stop(void);
static bool query(HANDLE dev, int cmd, int sub, int index, BYTE *r) {
    assert(dev == (void*)2 && (cmd == 254 || cmd == 2));
    if (!present) return false;
    memset(r,0,32);
    if (cmd == 2) {
        assert(sub == 3 && unlocked);
        r[0] = 2; r[1] = 3;
        ++reads;
        if (reads == read_unplug) return present = false;
        if (reads == 2) r[3] = 1;               // Row 0 column 0 tapped.
        if (reads >= 3) r[3+2*9] = 0x20;        // Last row, column 5 held.
        if (reads == 4) { r[2+2*5] = 0xff; r[3+2*5] = 0xc0; } // Encoder press. Other module bits ignored.
        if (reads == read_stop) request_stop();
    } else if (sub == 0) { r[0] = 6; if (index == 167 && sync) memcpy(r+13,"HSRG\1\1",6); }
    else if (sub == 8) { if (!lock_stuck) unlocked = false; }
    else if (sub == 5) {
        memset(r,255,32);
        r[0] = unlocked; r[1] = progress;
        memcpy(r+2, other_keys ? "\0\0\5\5" : "\0\5\5\5", 4);
    } else if (sub == 6) { ++starts; progress = true; counter = 50; stamp = now; }
    else {
        assert(sub == 7);
        ++polls;
        if (polls == unplug_at) return present = false;
        if (polls == stop_at) request_stop();
        bool holding = polls >= hold_from && polls != slip_at;
        if (progress) {
            if (now - stamp > 100 && holding) {
                stamp = now;
                if (!--counter) { progress = false; unlocked = true; }
            } else counter = 50;
        }
        r[0] = unlocked; r[1] = progress; r[2] = counter;
    }
    return true;
}
EOC
sed -n '/^\/\/ Vial unlock\./,/^\/\/ The first 648 bytes/{ /^\/\/ The first 648 bytes/!p; }' "$root/studio/discovery.c" >> "$work/test.c"
cat >> "$work/test.c" <<'EOC'
static void request_stop(void) {
    BYTE out[21];
    if (!gate.test) { gate.stop = 1; return; }
    // The simulated thread runs inside start, before its handle is stored.
    gate.thread = (void*)1;
    wait_result = WAIT_TIMEOUT;
    assert(studio_test_keys(2,out,21) == 1 && out[0] == 255 && !gate.stop); // Too soon after a key press.
    now += 500;
    assert(studio_test_keys(2,out,21) == 1 && gate.stop);
    wait_result = WAIT_OBJECT_0;
}
static int test_keys(BYTE *out) {
    starts = polls = reads = 0;
    assert(studio_test_keys(1,out,21) == 1);
    int result = studio_test_keys(0,out,21);
    assert(!opened && !gate.thread);
    return result;
}
static int unlock(void) {
    BYTE left;
    starts = polls = 0;
    assert(studio_unlock(1,&left,1) == 1);
    int result = studio_unlock(0,&left,1);
    assert(!opened && !gate.thread);
    return result;
}
int main(void) {
    BYTE left[2];
    assert(unlock() == -1);
    present = true;
    other_keys = true;
    assert(unlock() == -2 && !starts && !progress);
    other_keys = false;
    hold_from = 5;
    assert(unlock() == 0 && starts == 1 && polls == 54 && unlocked);
    assert(unlock() == 0 && !starts && !polls); // Already unlocked.
    unlocked = false;
    slip_at = 30; // Letting go restarts the countdown.
    assert(unlock() == 0 && polls == 80);
    slip_at = 0;
    unlocked = false;
    unplug_at = 20;
    assert(unlock() == -1 && !unlocked);
    unplug_at = 0;
    present = true;
    progress = false; // Power loss clears the firmware state.
    stop_at = 10;
    assert(unlock() == -5 && progress && !unlocked);
    stop_at = 0;
    assert(unlock() == 0 && !starts && unlocked); // A later attempt resumes it.
    assert(studio_unlock(1,left,2) == -1 && studio_unlock(3,left,1) == -1);
    assert(studio_unlock(0,left,1) == -1 && studio_unlock(2,left,1) == 0);
    live.dev = (void*)1;
    assert(studio_unlock(1,left,1) == -1);
    live.dev = NULL;
    assert(studio_unlock(1,left,1) == 1);
    wait_result = WAIT_TIMEOUT;
    assert(studio_unlock(0,left,1) == 1 && studio_unlock(1,left,1) == -1);
    wait_result = WAIT_OBJECT_0;
    assert(studio_unlock(2,left,1) == 0);
    BYTE out[21];
    unlocked = progress = false;
    read_stop = 5;
    assert(test_keys(out) == -3 && !starts); // Unknown matrix shape is never unlocked.
    sync = true;
    hold_from = 1;
    assert(test_keys(out) == 0 && starts == 1 && reads == 5 && !unlocked && out[0] == 255);
    assert(out[1+9] == 0x20 && !out[1] && out[11] == 1 && out[11+5] == 0x40 && out[11+9] == 0x20);
    for (int i = 1; i < 9; ++i) if (i != 5) assert(!out[11+i]);
    assert(studio_test_keys(2,out,21) == -1 && studio_test_keys(1,out,20) == -1);
    lock_stuck = true;
    assert(test_keys(out) == 2 && unlocked);
    lock_stuck = false;
    read_unplug = 3;
    assert(test_keys(out) == -1);
    puts("PASS unlock countdown, early release, unplug, stop, resume, unexpected keys and key test");
}
EOC
gcc -Wall -Wextra -Werror -std=c11 "$work/test.c" -o "$work/test"
timeout 20 "$work/test"

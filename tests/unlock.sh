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
static bool present, unlocked, progress, other_keys;
#define CloseHandle(x) ((x) == (void*)2 ? (void)--opened : (void)0)
#define WaitForSingleObject(h,ms) wait_result
#define CreateThread(a,b,fn,c,d,e) (fn(NULL), (void*)1)
static struct { HANDLE thread, dev; } live;
static void Sleep(unsigned ms) { now += ms; }
static HANDLE open_board(BOOL exclusive) {
    assert(exclusive && !opened);
    if (!present) return INVALID_HANDLE_VALUE;
    ++opened;
    return (void*)2;
}
static void request_stop(void);
static bool query(HANDLE dev, int cmd, int sub, int index, BYTE *r) {
    assert(dev == (void*)2 && cmd == 254 && !index);
    if (!present) return false;
    memset(r,0,32);
    if (sub == 0) r[0] = 6;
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
static void request_stop(void) { gate.stop = 1; }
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
    puts("PASS unlock countdown, early release, unplug, stop, resume and unexpected keys");
}
EOC
gcc -Wall -Wextra -Werror -std=c11 "$work/test.c" -o "$work/test"
timeout 20 "$work/test"

#!/usr/bin/env bash
# Exercise the real key writer against a simulated keymap. No HID access.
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
typedef int BOOL;
typedef void *HANDLE;
#define TRUE 1
#define FALSE 0
#define WINAPI
#define INFINITE 0xffffffffu
#define WAIT_TIMEOUT 258
#define WAIT_OBJECT_0 0
static int opened;
static DWORD wait_result, exit_code;
#define CloseHandle(x) ((x) == (void*)2 ? (void)--opened : (void)0)
#define WaitForSingleObject(h,ms) wait_result
#define CreateThread(a,b,fn,c,d,e) (exit_code = fn(NULL), (void*)1)
#define GetExitCodeThread(h,p) (*(p) = exit_code, 1)
static struct { HANDLE thread, dev; } live;
static BYTE keymap[8*220], knobs[8*4*4], reply[33];
static bool wide, present;
static int writes, fail_at, ignore_at, dead_at;
static int inspect(BYTE *out, size_t n, HANDLE *dev) {
    assert(n == 9 && !opened);
    if (!present) return -1;
    memset(out,0,n);
    out[2] = 8;
    out[8] = wide ? 4 : 0;
    *dev = (void*)2;
    ++opened;
    return 0;
}
static bool transfer(HANDLE dev, bool sending, BYTE *p) {
    assert(dev == (void*)2 && opened == 1);
    if (!present) return false;
    if (!sending) { memcpy(p,reply,33); return true; }
    memcpy(reply,p,33);
    unsigned rows = wide ? 10 : 12, cols = wide ? 11 : 6;
    if (p[1] == 0x12) {
        unsigned at = p[2]*256u + p[3];
        assert(p[4] <= 28 && at + p[4] <= 8*rows*cols*2);
        memcpy(reply+5,keymap+at,p[4]);
    } else if (p[1] == 4) {
        assert(wide && p[2] < 8 && p[3] == 5 && p[4] == 6);
        memcpy(reply+5,keymap + 2*((p[2]*rows + 5)*cols + 6),2);
    } else if (p[1] == 0xfe && p[2] == 3) {
        assert(wide && p[3] < 8 && p[4] == 3);
        memcpy(reply+1,knobs + p[3]*16 + 12,4);
    } else {
        BYTE *cell;
        if (p[1] == 0xfe) {
            assert(wide && p[2] == 4 && p[3] < 8 && p[4] == 3 && p[5] < 2);
            cell = knobs + p[3]*16 + 12 + 2*p[5];
        } else {
            assert(p[1] == 5 && p[2] < 8 && p[3] < rows);
            assert(p[4] < 6 || (wide && p[3] == 5 && p[4] == 6));
            if (!wide) assert(p[3] % 6 != 5); // Module rows are off limits.
            cell = keymap + 2*((p[2]*rows + p[3])*cols + p[4]);
        }
        ++writes;
        if (writes == dead_at) return present = false;
        if (writes != ignore_at) memcpy(cell, p + (p[1] == 0xfe ? 6 : 5), 2);
        if (writes == fail_at) return false; // Written, but the reply is lost.
    }
    return true;
}
EOC
sed -n '/^\/\/ Read five switch rows/,/^static int send_art(/{ /^static int send_art(/!p; }' "$root/studio/discovery.c" >> "$work/test.c"
cat >> "$work/test.c" <<'EOC'
static int save(BYTE *p) {
    writes = 0;
    assert(studio_write_keys(1,p,2016) == 1);
    int result = studio_write_keys(0,p,2016);
    assert(!opened && !writer.thread);
    return result;
}
static void trial(void) {
    BYTE p[2016], original[sizeof keymap], expected[sizeof keymap];
    unsigned rows = wide ? 10 : 12, cols = wide ? 11 : 6;
    for (unsigned i = 0; i < sizeof keymap; ++i) keymap[i] = i*37 + i/256;
    memcpy(original,keymap,sizeof keymap);
    present = false;
    memset(p,0,sizeof p);
    assert(save(p) == -1 && !writes);
    present = true;
    assert(studio_snapshot(1,p,1008) == 1 && studio_snapshot(0,p,1008) == 0);
    memcpy(p+1008,p,1008);
    assert(save(p) == 0 && !writes);
    // Layer 0 first key, layer 3 right-half row 5 column 2, layer 7 last key.
    unsigned cells[3] = {0, 3*60 + 5*6 + 2, 479};
    memcpy(expected,original,sizeof expected);
    for (int i = 0; i < 3; ++i) {
        unsigned c = cells[i], row = c/6%10;
        if (!wide) row += row/5;
        p[1008+2*c] = 0x52;
        p[1009+2*c] = 0x21+i;
        memcpy(expected + 2*((c/60*rows + row)*cols + c%6), p+1008+2*c, 2);
    }
    fail_at = 2;
    assert(save(p) == -3 && !memcmp(keymap,original,sizeof keymap));
    fail_at = 0;
    ignore_at = 2;
    assert(save(p) == -3 && !memcmp(keymap,original,sizeof keymap));
    ignore_at = 0;
    dead_at = 2;
    assert(save(p) == -4);
    dead_at = 0;
    present = true;
    memcpy(keymap,original,sizeof keymap);
    keymap[1] ^= 1; // Another app edited the keyboard after comparison.
    assert(save(p) == -2 && !writes);
    keymap[1] ^= 1;
    assert(save(p) == 0 && writes == 3 && !memcmp(keymap,expected,sizeof keymap));
    assert(save(p) == -2 && !writes); // The old comparison cannot be replayed.
    BYTE undo[2016];
    memcpy(undo,p+1008,1008);
    memcpy(undo+1008,p,1008);
    assert(save(undo) == 0 && !memcmp(keymap,original,sizeof keymap));
}
static void encoder(void) {
    BYTE p[2016], old_map[sizeof keymap], old_knobs[sizeof knobs];
    for (unsigned i = 0; i < sizeof knobs; ++i) knobs[i] = 200 - i;
    memcpy(old_map,keymap,sizeof keymap);
    memcpy(old_knobs,knobs,sizeof knobs);
    assert(studio_snapshot(1,p,1008) == 1 && studio_snapshot(0,p,1008) == 0);
    memcpy(p+1008,p,1008);
    if (!wide) {
        for (int i = 960; i < 1008; ++i) assert(p[i] == 255);
        p[1968] = 0;
        assert(save(p) == -1 && !writes && !memcmp(knobs,old_knobs,sizeof knobs));
        return;
    }
    // Layer 2 anticlockwise, layer 5 clockwise and layer 7 press.
    assert(!memcmp(p+960+12,knobs+2*16+12,4));
    unsigned at[3] = {2*3, 5*3+1, 7*3+2};
    for (int i = 0; i < 3; ++i) { p[1968+2*at[i]] = 0; p[1969+2*at[i]] = 0xa8+i; }
    ignore_at = 3;
    assert(save(p) == -3 && !memcmp(knobs,old_knobs,sizeof knobs) && !memcmp(keymap,old_map,sizeof keymap));
    ignore_at = 0;
    assert(save(p) == 0 && writes == 3);
    old_knobs[2*16+12] = 0; old_knobs[2*16+13] = 0xa8;
    old_knobs[5*16+14] = 0; old_knobs[5*16+15] = 0xa9;
    unsigned press = 2*((7*10+5)*11+6);
    old_map[press] = 0; old_map[press+1] = 0xaa;
    assert(!memcmp(knobs,old_knobs,sizeof knobs) && !memcmp(keymap,old_map,sizeof keymap));
}
int main(void) {
    BYTE p[2016] = {0};
    trial();
    encoder();
    wide = true;
    trial();
    encoder();
    assert(studio_write_keys(1,p,1008) == -1 && studio_write_keys(3,p,2016) == -1);
    assert(studio_write_keys(0,p,2016) == -1 && studio_write_keys(2,p,2016) == 0);
    live.dev = (void*)1;
    assert(studio_write_keys(1,p,2016) == -1);
    live.dev = NULL;
    assert(studio_write_keys(1,p,2016) == 1);
    wait_result = WAIT_TIMEOUT;
    assert(studio_write_keys(0,p,2016) == 1 && studio_write_keys(1,p,2016) == -1);
    wait_result = WAIT_OBJECT_0;
    assert(studio_write_keys(2,p,2016) == -2);
    puts("PASS key writes on both matrices, right encoder, stale comparison, lost reply, ignored write, unplug and restore");
}
EOC
gcc -Wall -Wextra -Werror -std=c11 "$work/test.c" -o "$work/test"
"$work/test"

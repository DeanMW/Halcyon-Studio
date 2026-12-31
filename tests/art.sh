#!/usr/bin/env bash
# Connect the real Windows artwork sender to the real TFT handler. No HID access.
set -euo pipefail
root=$(cd "$(dirname "$0")/.." && pwd)
work=$(mktemp -d)
trap 'rm -f "$work/test.c" "$work/test" "$work/studio_art.h"; rmdir "$work"' EXIT
python3 "$root/firmware/display_art.py" "$work/studio_art.h"
cat > "$work/test.c" <<'EOC'
#define main test_screen
#include "test_display.c"
#undef main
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
#define CloseHandle(x) ((x) == (void*)2 ? (void)--opened : (void)0)
static DWORD wait_result;
#define WaitForSingleObject(h,ms) wait_result
#define CreateThread(a,b,fn,c,d,e) (fn(NULL), (void*)1)
static struct { HANDLE thread, dev; } live, snapshot;
static BYTE reply[33];
static bool present, corrupt, dropped, lock_stuck, corrupt_kept;
static int support; // 0 no artwork, 1 four inks, 2 full colour, 3 full colour with storage
static BYTE old_art[25];
static unsigned sends;
static int inspect(BYTE *out, size_t n, HANDLE *dev) {
    assert(n == 9);
    if (!present) return -1;
    memset(out,0,n);
    *dev = (void*)2;
    ++opened;
    return 0;
}
static bool query(HANDLE dev, int cmd, int sub, int index, BYTE *r) {
    assert(dev && cmd == 254);
    memset(r,0,32);
    if (sub == 5) { r[0] = art_unlocked; return true; }
    if (sub == 8) { if (!lock_stuck) art_unlocked = false; return true; }
    assert(!sub && index == 167);
    if (support) { memcpy(r+23,"HSA",3); r[26] = '0' + support; }
    return true;
}
static bool transfer(HANDLE dev, bool sending, BYTE *p) {
    assert(dev);
    if (!sending) { memcpy(p,reply,33); return !dropped; }
    ++sends;
    assert(!p[0] && p[1] == 254 && p[2] == 84);
    memcpy(reply,p,33);
    if (support == 1) { // Minimal four-ink firmware, matching the released protocol.
        assert(!memcmp(p+3,"HSA1",4) && p[7] < 2);
        if (p[7]) memcpy(old_art,p+8,25); else memcpy(reply+8,old_art,25);
        reply[7] |= 0x80;
    } else {
        assert(p[6] == '0' + support && (support == 3 || p[7] < 3));
        reply[6] = '3'; // The temporary part of format 2 is unchanged in format 3.
        studio_art_command(reply+1,32);
        reply[6] = p[6];
    }
    if (corrupt && !p[7]) reply[20] ^= 1;
    if (corrupt_kept && p[7] == 4) reply[20] ^= 1;
    return true;
}
static int studio_inspect(BYTE *o, size_t n) { (void)o; (void)n; abort(); }
static int studio_onboard(int s, BYTE *p, size_t n) { (void)s; (void)p; (void)n; abort(); }
EOC
sed -i '1i #include <stdlib.h>' "$work/test.c"
sed -n '/^enum { LIGHT_OLD/p' "$root/studio/discovery.c" >> "$work/test.c"
sed -n '/^static int send_art(/,$p' "$root/studio/discovery.c" >> "$work/test.c"
cat >> "$work/test.c" <<'EOC'
static int run(int action, BYTE *p) {
    assert(studio_lighting(action,p,LIGHT_SIZE) == 1);
    int result = studio_lighting(0,p,LIGHT_SIZE);
    assert(!opened && !lighting.thread && !lighting.can_save);
    return result;
}
static int send(BYTE *p) { return run(5,p); }
int main(void) {
    BYTE p[LIGHT_SIZE] = {0xe4};
    p[24] = 0x30;
    for (int i=0; i<99; ++i) { p[26+i*3] = i; p[27+i*3] = 255; p[28+i*3] = 200-i; }
    assert(studio_lighting(5,p,25) == -1 && studio_lighting(7,p,LIGHT_SIZE) == -1);
    assert(send(p) == -1 && !sends);
    present = true;
    assert(send(p) == -2 && !sends && !custom_art);
    support = 1;
    assert(send(p) == -7 && !sends);
    p[25] = 1;
    assert(send(p) == 0 && sends == 2 && !memcmp(old_art,p,25) && !custom_art);
    support = 2;
    sends = 0;
    p[25] = 0;
    snapshot.thread = (void*)1;
    assert(studio_lighting(5,p,LIGHT_SIZE) == -1 && !sends);
    snapshot.thread = NULL;
    assert(send(p) == 0 && sends == 27 && custom_art && !memcmp(artwork,p+26,297));
    assert(!display_module_housekeeping_task_user(false));
    for (int i=0; i<99; ++i) assert(hues[i/9][i%9] == i && screen[i/9][i%9] == 200-i);
    corrupt = true;
    assert(send(p) == -4);
    corrupt = false;
    dropped = true;
    p[26] = 50;
    assert(send(p) == -4 && artwork[0] == 0); // An interrupted upload never shows.
    dropped = false;
    // A running transfer blocks a second one until its result is collected.
    assert(studio_lighting(5,p,LIGHT_SIZE) == 1);
    wait_result = WAIT_TIMEOUT;
    assert(studio_lighting(0,p,LIGHT_SIZE) == 1 && studio_lighting(5,p,LIGHT_SIZE) == -1);
    wait_result = WAIT_OBJECT_0;
    assert(studio_lighting(0,p,LIGHT_SIZE) == 0 && artwork[0] == 50);
    assert(studio_lighting(3,p,LIGHT_SIZE) == -1); // Artwork never authorizes a lighting save.
    // Keeping a drawing needs storage support and an unlocked keyboard, then locks it again.
    sends = 0;
    assert(run(6,p) == -8 && !sends);
    support = 3;
    p[26] = 60;
    assert(run(6,p) == -3 && !sends && !have_art && artwork[0] == 50);
    assert(send(p) == 0 && artwork[0] == 60 && !have_art);
    art_unlocked = true;
    p[26] = 70;
    sends = 0;
    assert(run(6,p) == 0 && sends == 41 && have_art && !memcmp(kept_art,p+26,297) && !art_unlocked);
    art_unlocked = lock_stuck = true;
    assert(run(6,p) == 2 && art_unlocked);
    lock_stuck = false;
    corrupt_kept = true;
    assert(run(6,p) == -4 && !art_unlocked);
    corrupt_kept = false;
    art_unlocked = true;
    dropped = true;
    p[26] = 80;
    assert(run(6,p) == -4 && kept_art[0] == 70);
    dropped = false;
    puts("PASS artwork capability check, transfer, readback, corruption, lost reply, busy state, older firmware, verified save and relock");
}
EOC
gcc -Wall -Wextra -Werror -std=c11 -I"$root/firmware" -I"$work" "$work/test.c" -o "$work/test"
"$work/test"

#!/usr/bin/env bash
# Connect the real Windows packet builder to the real firmware handler in RAM.
set -euo pipefail
root=$(cd "$(dirname "$0")/.." && pwd)
work=$(mktemp -d)
trap 'rm -f "$work/test.c" "$work/test"; rmdir "$work"' EXIT
cat > "$work/test.c" <<'EOF'
#define main test_storage
#include "test_profile.c"
#undef main
typedef unsigned char BYTE;
typedef void *HANDLE;
typedef int BOOL;
#define TRUE 1
#define FALSE 0
#define CloseHandle(x) ((void)0)
static BYTE reply[33], map_data[648] = {6,1,8,1,0,128,68};
static bool corrupt, lock_stuck;
static int device; // Firmware generation: 0 without profile storage, 1 four swatches, 2 full colour.
static unsigned sends;
static int inspect(BYTE *out, size_t n, HANDLE *dev) {
    memcpy(out, map_data, n);
    *dev = map_data;
    return 0;
}
static bool query(HANDLE dev, int cmd, int sub, int index, BYTE *r) {
    assert(dev && cmd == 254);
    memset(r,0,32);
    if (sub == 5) r[0] = vial_unlocked;
    else if (sub == 8) { if (!lock_stuck) vial_unlocked = false; }
    else if (index == 167 && device) memcpy(r+13, device == 1 ? "HSRG\1\1HSP1" : "HSRG\1\1HSP2", 10);
    return true;
}
// Minimal version 1 storage, matching the released protocol.
static BYTE old[69], old_staged[69];
static unsigned old_writes;
static void old_command(uint8_t *m) {
    assert(m[4] == 1 && m[6] < 3);
    m[7] = 1;
    if (m[5] == 0) memcpy(m+9, old + 23*m[6], 23);
    if (m[5] == 1) memcpy(old_staged + 23*m[6], m+9, 23);
    if (m[5] == 2) {
        if (checksum(old_staged,69) != word(m+9)) { m[7] = 0; return; }
        memcpy(old, old_staged, 69);
        ++old_writes;
    }
}
static bool transfer(HANDLE dev, bool sending, BYTE *p) {
    assert(dev);
    if (sending) {
        ++sends;
        assert(p[1] == 254 && p[2] == 83);
        memcpy(reply,p,33);
        if (device == 1) old_command(reply+1); else studio_profile_command(reply+1,32);
        if (corrupt && !p[6]) reply[10] ^= 1;
    } else memcpy(p,reply,33);
    return true;
}
EOF
sed -n '/^enum { LIGHT_OLD/p;/^int studio_onboard(/,/^}/p' "$root/studio/discovery.c" >> "$work/test.c"
cat >> "$work/test.c" <<'EOF'
// Run the GUI worker synchronously. Polling still owns the job result.
typedef unsigned DWORD;
#define WINAPI
#define INFINITE 0xffffffffu
#define WAIT_TIMEOUT 258
#define WAIT_OBJECT_0 0
#define WaitForSingleObject(h,ms) WAIT_OBJECT_0
#define CreateThread(a,b,fn,c,d,e) (fn(NULL), (void*)1)
static struct { HANDLE thread, dev; } live, snapshot;
static int studio_inspect(BYTE *out, size_t n) {
    HANDLE dev;
    return inspect(out,n,&dev);
}
EOF
cat >> "$work/test.c" <<'EOF'
static int send_art(const BYTE *p, BOOL save) { (void)p; (void)save; assert(false); return -1; }
EOF
sed -n '/^\/\/ GUI lighting transfer/,$p' "$root/studio/discovery.c" >> "$work/test.c"
cat >> "$work/test.c" <<'EOF'
int main(void) {
    memset(flash, 255, 2 * FLASH_SECTOR_SIZE);
    BYTE p[LIGHT_SIZE] = {0};
    memcpy(p,map_data,648);
    p[718] = 7; p[719] = 255; p[720] = 128;
    p[LIGHT_SIZE-1] = 90;
    assert(studio_onboard(1,p,LIGHT_SIZE) == -2 && !sends);
    device=2;
    assert(studio_onboard(1,p,LIGHT_SIZE) == -3 && !sends);
    assert(studio_onboard(0,p,LIGHT_SIZE) == -5 && !writes);
    vial_unlocked=true;
    p[12]++;
    assert(studio_onboard(1,p,LIGHT_SIZE) == -2 && !writes);
    p[12]--;
    assert(studio_onboard(1,p,LIGHT_SIZE) == 0 && writes == 1 && !vial_unlocked);
    assert(studio_onboard(1,p,LIGHT_SIZE) == -3 && writes == 1);
    vial_unlocked=true;
    assert(studio_onboard(1,p,LIGHT_SIZE) == 0 && writes == 1 && !vial_unlocked);
    vial_unlocked=lock_stuck=true;
    assert(studio_onboard(1,p,LIGHT_SIZE) == 2 && writes == 1);
    assert(studio_onboard(0,p,LIGHT_SIZE) == 0 && vial_unlocked);
    lock_stuck=false;
    corrupt=true;
    assert(studio_onboard(1,p,LIGHT_SIZE) == -6 && !vial_unlocked);
    corrupt=false;
    vial_unlocked=false;
    load_profile();
    assert(studio_onboard(0,p,LIGHT_SIZE) == 0 && writes == 1);
    corrupt=true;
    assert(studio_onboard(0,p,LIGHT_SIZE) == -6);
    corrupt=false;
    vial_unlocked=true;
    assert(studio_lighting(3,p,LIGHT_SIZE) == -1);
    assert(studio_lighting(1,p,LIGHT_SIZE) == 1 && studio_lighting(0,p,LIGHT_SIZE) == 0);
    assert(studio_lighting(2,p,LIGHT_SIZE) == 1 && studio_lighting(0,p,LIGHT_SIZE) == 0);
    assert(studio_lighting(3,p,LIGHT_SIZE) == -1);
    p[720]=100;
    assert(studio_lighting(2,p,LIGHT_SIZE) == 1 && studio_lighting(0,p,LIGHT_SIZE) == -6);
    assert(studio_lighting(4,p,LIGHT_SIZE) == 0 && studio_lighting(3,p,LIGHT_SIZE) == -1);
    assert(writes == 1);
    assert(studio_lighting(2,p,LIGHT_SIZE) == 1 && studio_lighting(0,p,LIGHT_SIZE) == -6);
    memset(p,0,sizeof p);
    assert(studio_lighting(3,p,LIGHT_SIZE) == 1 && studio_lighting(0,p,LIGHT_SIZE) == 0);
    assert(saved[2] == 100 && saved[407] == 90 && writes == 2);
    assert(studio_lighting(3,p,LIGHT_SIZE) == -1);
    // Older firmware gets the four-swatch record only when it is exact.
    device=1;
    memcpy(p,map_data,648);
    memset(p+648,0x21,68);
    p[716]=3;
    vial_unlocked=true;
    unsigned before = sends;
    assert(studio_onboard(0,p,LIGHT_SIZE) == -7 && studio_onboard(1,p,LIGHT_SIZE) == -7 && sends == before);
    p[717]=1;
    assert(studio_onboard(0,p,LIGHT_SIZE) == -6 && !old_writes);
    assert(studio_onboard(1,p,LIGHT_SIZE) == 0 && old_writes == 1 && old[68] == 3 && !vial_unlocked);
    assert(studio_onboard(0,p,LIGHT_SIZE) == 0 && writes == 2);
    puts("PASS profile transfer, reboot, readback mismatch, GUI cancellation, verified save, relock and older firmware");
}
EOF
gcc -Wall -Wextra -Werror -std=c11 -I"$root/firmware" "$work/test.c" -o "$work/test"
"$work/test"

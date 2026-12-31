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
static bool support, corrupt, lock_stuck;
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
    else if (index == 167 && support) memcpy(r+13, "HSRG\1\1HSP1",10);
    return true;
}
static bool transfer(HANDLE dev, bool sending, BYTE *p) {
    assert(dev);
    if (sending) {
        ++sends;
        assert(p[1] == 254 && p[2] == 83);
        memcpy(reply,p,33);
        studio_profile_command(reply+1,32);
        if (corrupt && !p[6]) reply[10] ^= 1;
    } else memcpy(p,reply,33);
    return true;
}
EOF
sed -n '/^int studio_onboard(/,/^}/p' "$root/studio/discovery.c" >> "$work/test.c"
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
static int send_art(const BYTE *p) { (void)p; assert(false); return -1; }
EOF
sed -n '/^\/\/ GUI lighting transfer/,$p' "$root/studio/discovery.c" >> "$work/test.c"
cat >> "$work/test.c" <<'EOF'
int main(void) {
    memset(flash, 255, sizeof flash);
    BYTE p[717] = {0};
    memcpy(p,map_data,648);
    p[648] = 0x41;
    p[716] = 2;
    assert(studio_onboard(1,p,717) == -2 && !sends);
    support=true;
    assert(studio_onboard(1,p,717) == -3 && !sends);
    assert(studio_onboard(0,p,717) == -5 && !writes);
    vial_unlocked=true;
    p[12]++;
    assert(studio_onboard(1,p,717) == -2 && !writes);
    p[12]--;
    assert(studio_onboard(1,p,717) == 0 && writes == 1 && !vial_unlocked);
    assert(studio_onboard(1,p,717) == -3 && writes == 1);
    vial_unlocked=true;
    assert(studio_onboard(1,p,717) == 0 && writes == 1 && !vial_unlocked);
    vial_unlocked=lock_stuck=true;
    assert(studio_onboard(1,p,717) == 2 && writes == 1);
    assert(studio_onboard(0,p,717) == 0 && vial_unlocked);
    lock_stuck=false;
    corrupt=true;
    assert(studio_onboard(1,p,717) == -6 && !vial_unlocked);
    corrupt=false;
    vial_unlocked=false;
    load_profile();
    assert(studio_onboard(0,p,717) == 0 && writes == 1);
    corrupt=true;
    assert(studio_onboard(0,p,717) == -6);
    corrupt=false;
    vial_unlocked=true;
    assert(studio_lighting(3,p,717) == -1);
    assert(studio_lighting(1,p,717) == 1 && studio_lighting(0,p,717) == 0);
    assert(studio_lighting(2,p,717) == 1 && studio_lighting(0,p,717) == 0);
    assert(studio_lighting(3,p,717) == -1);
    p[716]=3;
    assert(studio_lighting(2,p,717) == 1 && studio_lighting(0,p,717) == -6);
    assert(studio_lighting(4,p,717) == 0 && studio_lighting(3,p,717) == -1);
    assert(writes == 1);
    assert(studio_lighting(2,p,717) == 1 && studio_lighting(0,p,717) == -6);
    memset(p,0,sizeof p);
    assert(studio_lighting(3,p,717) == 1 && studio_lighting(0,p,717) == 0);
    assert(saved[68] == 3 && writes == 2);
    assert(studio_lighting(3,p,717) == -1);
    puts("PASS profile transfer, reboot, readback mismatch, GUI cancellation, verified save and relock");
}
EOF
gcc -Wall -Wextra -Werror -std=c11 -I"$root/firmware" "$work/test.c" -o "$work/test"
"$work/test"

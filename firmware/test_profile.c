// SPDX-License-Identifier: GPL-2.0-or-later
#include <stdint.h>
#include <stdbool.h>
#include <string.h>
#include <assert.h>
#include <stdio.h>
#define STUDIO_HOST_TEST
#define RGB_MATRIX_LED_COUNT 68
#define RGB_MATRIX_VIALRGB_DIRECT 1
typedef struct { uint8_t h,s,v; } HSV;
static HSV g_direct_mode_colors[68];
static bool vial_unlocked, master = true;
static unsigned layer_state, writes, limit = 256;
#define FLASH_SECTOR_SIZE 4096
static uint8_t flash[2][FLASH_SECTOR_SIZE];
static bool is_transport_connected(void) { return true; }
static bool is_keyboard_master(void) { return master; }
static void rgb_matrix_enable_noeeprom(void) {}
static void rgb_matrix_mode_noeeprom(int m) { assert(m == 1); }
static const uint8_t *slot(unsigned n) { return flash[n]; }
static void write_slot(unsigned n, const uint8_t *page) {
    ++writes;
    memset(flash[n], 255, FLASH_SECTOR_SIZE);
    memcpy(flash[n], page, limit);
}
#include "studio_profile.h"

static uint8_t data[69];
static bool command(unsigned op, unsigned piece, bool bad) {
    uint8_t m[32] = {254,83,'H','S',1,op,piece};
    if (op == 1 && piece < 3) memcpy(m+9, data+23*piece, 23);
    if (op == 2) {
        uint32_t crc = checksum(data, 69) ^ bad;
        memcpy(m+9, &crc, 4);
    }
    studio_profile_command(m, sizeof m);
    if (op == 0 && m[7]) assert(!memcmp(m+9, data+23*piece, 23));
    return m[7];
}
static bool save(bool bad) {
    for (unsigned i=0; i<3; ++i) assert(command(1,i,false));
    return command(2,0,bad);
}
int main(void) {
    assert(checksum((const uint8_t *)"123456789",9) == 0xcbf43926);
    load_profile();
    assert(!active && !command(0,0,false) && !command(1,0,false));
    vial_unlocked = true;
    assert(!command(1,2,false) && !command(2,0,false));
    assert(!save(false));
    data[68] = 2;
    data[0] = 0x51;
    assert(!save(false));
    data[0] = 0x41;
    data[67] = 4;
    assert(!save(true) && !writes);
    assert(!save(false) && !writes);
    memset(flash, 255, sizeof flash);
    flash[0][4095] = 0;
    assert(!save(false) && !writes);
    flash[0][4095] = 255;
    flash[0][20] = 0;
    assert(!save(false) && !writes);
    flash[0][20] = 255;
    assert(save(false) && save(false) && writes == 1);
    assert(g_direct_mode_colors[0].v == 54 && !g_direct_mode_colors[67].v);
    layer_state = 2;
    render_profile();
    assert(g_direct_mode_colors[0].h == 235 && g_direct_mode_colors[1].v == 26);
    layer_state = 0;
    render_profile();
    assert(g_direct_mode_colors[0].h == 141);
    studio_profile_select(false);
    assert(!active);
    data[0] = 2;
    for (limit=0;limit<CHECK+4;++limit) {
        assert(!save(false));
        load_profile();
        assert(active && saved[0] == 0x41);
    }
    limit=256;
    assert(save(false));
    load_profile();
    vial_unlocked=false;
    for (int i=0;i<3;i++) assert(command(0,i,false));
    flash[current][10] ^= 1;
    load_profile();
    assert(saved[0] == 0x41);
    puts("PASS profile validation, lock, layers, deduplication, interrupted writes, readback and recovery");
    return 0;
}

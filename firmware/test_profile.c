// SPDX-License-Identifier: GPL-2.0-or-later
#include <stdint.h>
#include <stdbool.h>
#include <string.h>
#include <assert.h>
#include <stdio.h>
#define STUDIO_HOST_TEST
#define RGB_MATRIX_LED_COUNT 68
#define RGB_MATRIX_MAXIMUM_BRIGHTNESS 128
#define RGB_MATRIX_VIALRGB_DIRECT 1
typedef struct { uint8_t h,s,v; } HSV;
static HSV g_direct_mode_colors[68];
static bool vial_unlocked, master = true;
static unsigned layer_state, writes, limit = 512;
#define FLASH_SECTOR_SIZE 4096
static uint8_t memory[4][FLASH_SECTOR_SIZE];
static uint8_t (*const flash)[FLASH_SECTOR_SIZE] = memory + 2; // Lighting sectors
static bool is_transport_connected(void) { return true; }
static bool is_keyboard_master(void) { return master; }
static void rgb_matrix_enable_noeeprom(void) {}
static void rgb_matrix_mode_noeeprom(int m) { assert(m == 1); }
static const uint8_t *sector(unsigned n) { return memory[n]; }
static void write_sector(unsigned n, const uint8_t *page) {
    ++writes;
    memset(memory[n], 255, FLASH_SECTOR_SIZE);
    memcpy(memory[n], page, limit);
}
#include "studio_profile.h"

static uint8_t data[PROFILE_SIZE];
static bool command(unsigned op, unsigned piece, bool bad) {
    uint8_t m[32] = {254,83,'H','S',2,op,piece};
    if (op == 1 && piece < PIECES) memcpy(m+9, data+23*piece, 23);
    if (op == 2) {
        uint32_t crc = checksum(data, PROFILE_SIZE) ^ bad;
        memcpy(m+9, &crc, 4);
    }
    studio_profile_command(m, sizeof m);
    if (op == 0 && m[7]) assert(!memcmp(m+9, data+23*piece, 23));
    return m[7];
}
static bool save(bool bad) {
    for (unsigned i=0; i<PIECES; ++i) assert(command(1,i,false));
    return command(2,0,bad);
}
static void old_record(uint8_t *p, uint32_t seq) {
    memset(p, 255, FLASH_SECTOR_SIZE);
    memcpy(p, "HSP1", 4);
    memcpy(p+4, &seq, 4);
    memset(p+8, 0, 68);
    p[8] = 0x41;
    p[8+67] = 4;
    p[8+68] = 2;
    uint32_t crc = checksum(p, 77);
    memcpy(p+77, &crc, 4);
}
int main(void) {
    assert(checksum((const uint8_t *)"123456789",9) == 0xcbf43926);
    memset(flash, 255, 2 * FLASH_SECTOR_SIZE);
    load_profile();
    assert(!active && !command(0,0,false) && !command(1,0,false));
    vial_unlocked = true;
    assert(!command(1,2,false) && !command(2,0,false) && !command(1,PIECES,false));
    // Two different frames, including an off LED and the brightest allowed value.
    for (unsigned i=0;i<68;++i) {
        data[i*3] = i; data[i*3+1] = 200; data[i*3+2] = 128;
        data[FRAME+i*3] = i; data[FRAME+i*3+1] = 200; data[FRAME+i*3+2] = i == 67 ? 0 : 60;
    }
    data[2] = 129;
    assert(!save(false) && !writes);
    data[2] = 128;
    data[PROFILE_SIZE-1] = 1;
    assert(!save(false) && !writes);
    data[PROFILE_SIZE-1] = 0;
    assert(!save(true) && !writes);
    flash[0][4095] = 0;
    assert(!save(false) && !writes);
    flash[0][4095] = 255;
    flash[0][20] = 0;
    assert(!save(false) && !writes);
    flash[0][20] = 255;
    assert(save(false) && save(false) && writes == 1);
    assert(g_direct_mode_colors[67].h == 67 && g_direct_mode_colors[67].v == 128);
    layer_state = 2;
    render_profile();
    assert(!g_direct_mode_colors[67].v && g_direct_mode_colors[1].v == 60);
    layer_state = 0;
    render_profile();
    assert(g_direct_mode_colors[1].v == 128);
    studio_profile_select(false);
    assert(!active);
    data[0] = 99;
    for (limit=0;limit<CHECK+4;++limit) {
        assert(!save(false));
        load_profile();
        assert(active && saved[0] == 0);
    }
    limit = 512;
    assert(save(false));
    load_profile();
    vial_unlocked = false;
    for (unsigned i=0;i<PIECES;i++) assert(command(0,i,false));
    flash[current][10] ^= 1;
    load_profile();
    assert(saved[0] == 0);

    // A version 1 record keeps its look, then alternates with new records.
    memset(flash, 255, 2 * FLASH_SECTOR_SIZE);
    old_record(flash[0], 6);
    old_record(flash[1], 7);
    flash[1][8] = 0x55;
    load_profile();
    assert(active && current == 0);
    assert(g_direct_mode_colors[0].h == 141 && g_direct_mode_colors[0].v == 54);
    assert(g_direct_mode_colors[1].h == 155 && g_direct_mode_colors[1].v == 26 && !g_direct_mode_colors[67].v);
    layer_state = 2;
    render_profile();
    assert(g_direct_mode_colors[0].h == 235 && g_direct_mode_colors[0].v == 57 && g_direct_mode_colors[1].v == 26);
    layer_state = 0;
    old_record(flash[1], 7);
    load_profile();
    assert(current == 1);
    vial_unlocked = true;
    for (limit=0;limit<CHECK+4;++limit) {
        assert(!save(false));
        load_profile();
        assert(active && current == 1 && saved[0] == 141);
    }
    limit = 512;
    assert(save(false) && current == 0 && word(flash[0]+4) == 8 && save(false));
    data[0] = 98;
    assert(save(false) && current == 1 && !memcmp(flash[1], "HSP2", 4));
    load_profile();
    assert(saved[0] == 98);
    // The drawing has its own sectors and never disturbs the lighting record.
    uint8_t art[ART_BYTES], light[2 * FLASH_SECTOR_SIZE];
    memcpy(light, flash, sizeof light);
    memset(memory, 255, 2 * FLASH_SECTOR_SIZE);
    for (unsigned i=0;i<ART_BYTES;++i) art[i] = i;
    unsigned count = writes;
    vial_unlocked = false;
    assert(!studio_art_stored() && !studio_art_save(art) && writes == count);
    vial_unlocked = true;
    memory[0][4095] = 0;
    assert(!studio_art_save(art) && writes == count);
    memory[0][4095] = 255;
    memory[0][9] = 0;
    assert(!studio_art_save(art) && writes == count);
    memory[0][9] = 255;
    assert(studio_art_save(art) && studio_art_save(art) && writes == count + 1);
    assert(!memcmp(studio_art_stored(), art, ART_BYTES));
    art[0] = 77;
    for (limit=0;limit<ART_CHECK+4;++limit) {
        assert(!studio_art_save(art));
        assert(studio_art_stored()[0] == 0);
    }
    limit = 512;
    assert(studio_art_save(art) && studio_art_stored() == memory[1] + 8 && studio_art_stored()[0] == 77);
    art[0] = 78;
    assert(studio_art_save(art) && studio_art_stored() == memory[0] + 8);
    memory[0][100] ^= 1;
    assert(studio_art_stored()[0] == 77);
    assert(!memcmp(light, flash, sizeof light));
    puts("PASS profile validation, lock, layers, deduplication, interrupted writes, readback, recovery, version 1 upgrade and startup drawing");
    return 0;
}

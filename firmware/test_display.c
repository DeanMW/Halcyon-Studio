// SPDX-License-Identifier: GPL-3.0-or-later
#include <assert.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#define STUDIO_HOST_TEST
#define LCD_WIDTH 135
#define LCD_HEIGHT 240
enum { lcd_surface = 1, lcd = 2 };
static unsigned layer_state, default_layer_state = 1, tiles, frames;
static bool fail;
static uint8_t screen[16][9], hues[16][9];
static uint8_t get_highest_layer(unsigned mask) {
    uint8_t result = 0;
    while (mask >>= 1) ++result;
    return result;
}
static bool qp_rect(int surface, unsigned x, unsigned y, unsigned r, unsigned b,
                    uint8_t h, uint8_t s, uint8_t v, bool fill) {
    assert(surface == lcd_surface && r < LCD_WIDTH && b < LCD_HEIGHT && fill);
    assert(r == x+14 && b == y+14 && x%15 == 0 && y%15 == 0);
    (void)s;
    hues[y/15][x/15] = h;
    screen[y/15][x/15] = v;
    ++tiles;
    return true;
}
static bool qp_surface_draw(int from, int to, int x, int y, bool full) {
    assert(from == lcd_surface && to == lcd && !x && !y);
    assert(tiles == (full ? 159u : 15u));
    tiles = 0;
    ++frames;
    return !fail;
}
static bool qp_flush(int target) { return target == lcd; }
// Stand-in for the flash record, which test_profile.c covers.
static uint8_t kept_art[312];
static bool have_art, art_unlocked;
bool studio_art_save(const uint8_t *art) {
    if (!art_unlocked) return false;
    memcpy(kept_art, art, sizeof kept_art);
    return have_art = true;
}
const uint8_t *studio_art_stored(void) { return have_art ? kept_art : NULL; }
#include "studio_display.c"

static void check(unsigned mask, unsigned layer) {
    layer_state = mask;
    assert(!display_module_housekeeping_task_user(false));
    assert(last_digit == layer && screen[1][4] == 237 && screen[5][4] == 205);
    for (int y=0; y<5; ++y)
        for (int x=0; x<3; ++x)
            assert(screen[y+11][x+3] == ((studio_DIGITS[layer][y] & (4 >> x)) ? 255 : 38));
}

int main(void) {
    check(0,0);
    for (int i=0; i<1000; ++i) check(0,0);
    assert(frames == 1 && !tiles);
    for (unsigned i=1; i<8; ++i) check((1u << i) | 2, i);
    check(2,1);
    check(0,0);
    assert(frames == 10);
    suspend_wakeup_init_user();
    check(0,0);
    assert(frames == 11);
    fail = true;
    layer_state = 2;
    assert(!display_module_housekeeping_task_user(false) && last_digit == 255);
    fail = false;
    check(2,1);
    assert(frames == 13 && display_module_housekeeping_task_user(true));
    // Any colour per cell, shown only after every piece arrives in order.
    uint8_t cells[ART_SIZE] = {0};
    for (unsigned i=0; i<ART_CELLS; ++i) { cells[i*3] = i; cells[i*3+1] = 200; cells[i*3+2] = 255-i; }
    uint8_t packet[32] = {254,84,'H','S','A','3'};
#define SEND(operation, index) (packet[6]=(operation), packet[7]=(index), studio_art_command(packet,32), packet[6] == ((operation)|0x80))
#define LOAD(index) memcpy(packet+8, cells+(index)*ART_PIECE, ART_PIECE)
    assert(!SEND(0,0) && !SEND(2,0) && !SEND(1,1) && !SEND(1,ART_PIECES) && !SEND(3,0) && !SEND(4,0) && !SEND(5,0));
    for (unsigned i=0; i<ART_PIECES-1; ++i) { LOAD(i); assert(SEND(1,i)); }
    assert(!SEND(2,0) && !custom_art);
    cells[ART_SIZE-1] = 1;
    for (unsigned i=0; i<ART_PIECES; ++i) { LOAD(i); assert(SEND(1,i)); }
    assert(!SEND(2,0) && !custom_art);
    cells[ART_SIZE-1] = 0;
    for (unsigned i=0; i<ART_PIECES; ++i) { LOAD(i); assert(SEND(1,i)); }
    packet[6] = 2;
    studio_art_command(packet,31);
    assert(!custom_art && SEND(2,0) && custom_art);
    assert(!display_module_housekeeping_task_user(false));
    for (unsigned i=0; i<ART_CELLS; ++i) assert(hues[i/9][i%9] == i && screen[i/9][i%9] == 255-i);
    assert(last_digit == 1 && screen[11][0] == 38);
    for (unsigned i=0; i<ART_PIECES; ++i) { LOAD(i); assert(SEND(1,i)); }
    assert(SEND(2,0) && last_digit == 1);
    for (unsigned i=0; i<ART_PIECES; ++i) {
        memset(packet+8,0,24);
        assert(SEND(0,i) && !memcmp(packet+8, cells+i*ART_PIECE, ART_PIECE));
    }
    layer_state = 4;
    assert(!display_module_housekeeping_task_user(false));
    assert(last_digit == 2 && screen[10][8] == 255-98);
    // Keep it, then restart: the drawing replaces the lily without Studio.
    assert(!SEND(3,0) && !SEND(4,0) && !have_art);
    art_unlocked = true;
    assert(SEND(3,0) && SEND(4,12) && !memcmp(packet+8, cells+12*ART_PIECE, ART_PIECE) && !SEND(4,ART_PIECES));
    custom_art = art_loaded = false;
    last_digit = 255;
    memset(artwork, 0, sizeof artwork);
    memset(hues, 0, sizeof hues);
    assert(!display_module_housekeeping_task_user(false));
    for (unsigned i=0; i<ART_CELLS; ++i) assert(hues[i/9][i%9] == i);
    puts("PASS TFT bounds, layers, wake, retry, full-colour artwork upload, readback and startup drawing");
    return 0;
}

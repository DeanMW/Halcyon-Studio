// SPDX-License-Identifier: GPL-2.0-or-later
#include <assert.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#define STUDIO_HOST_TEST
#define LCD_WIDTH 135
#define LCD_HEIGHT 240
enum { lcd_surface = 1, lcd = 2 };
static unsigned layer_state, default_layer_state = 1, tiles, frames;
static bool fail;
static uint8_t screen[16][9];
static uint8_t get_highest_layer(unsigned mask) {
    uint8_t result = 0;
    while (mask >>= 1) ++result;
    return result;
}
static bool qp_rect(int surface, unsigned x, unsigned y, unsigned r, unsigned b,
                    uint8_t h, uint8_t s, uint8_t v, bool fill) {
    assert(surface == lcd_surface && r < LCD_WIDTH && b < LCD_HEIGHT && fill);
    assert(r == x+14 && b == y+14 && x%15 == 0 && y%15 == 0 && h && s);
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
    puts("PASS TFT bounds, eight layers, release, idle, wake, transfer retry");
}

// SPDX-License-Identifier: GPL-2.0-or-later
#ifndef STUDIO_HOST_TEST
#    include "halcyon.h"
#    include "hlc_tft_display.h"
#endif
#include "studio_art.h"
#include <string.h>

_Static_assert(LCD_WIDTH == 135 && LCD_HEIGHT == 240, "Portrait Halcyon TFT only");
static uint8_t last_digit = 255;
static uint8_t artwork[25];
static bool custom_art;

// 99 row-major cells, four 2-bit palette indices per byte, low pair first.
// Keep the physical layer digit outside the upload. No flash writes.
void studio_art_command(uint8_t *msg, uint8_t len) {
    if (len != 32 || memcmp(msg + 2, "HSA1", 4)) return;
    if (msg[6] == 1) {
        if (msg[31] & 0xc0) return;
        if (!custom_art || memcmp(artwork, msg + 7, sizeof artwork)) {
            memcpy(artwork, msg + 7, sizeof artwork);
            custom_art = true;
            last_digit = 255;
        }
    } else if (msg[6] == 0 && custom_art) {
        memcpy(msg + 7, artwork, sizeof artwork);
    } else return;
    msg[6] |= 0x80;
}

static uint8_t art_pixel(unsigned x, unsigned y) {
    if (y >= 11) return 0;
    if (!custom_art) return studio_LILY[y][x];
    unsigned i = y * 9 + x;
    return (artwork[i / 4] >> (2 * (i % 4))) & 3;
}

static bool tile(unsigned x, unsigned y, uint8_t ink) {
    // Quantum Painter uses 8-bit HSV. Studio previews the corresponding RGB565.
    static const uint8_t hsv[][3] = {{156,168,38}, {242,132,237}, {114,163,205}, {26,47,255}};
    const uint8_t *c = hsv[ink];
    return qp_rect(lcd_surface, x*15, y*15, x*15+14, y*15+14, c[0], c[1], c[2], true);
}

void suspend_wakeup_init_user(void) {
    last_digit = 255;
}

bool display_module_housekeeping_task_user(bool second_display) {
    if (second_display) {
        last_digit = 255;
        return true;
    }
    uint8_t layer = get_highest_layer(layer_state | default_layer_state);
    if (layer >= 8) layer = 0;
    if (layer == last_digit) return false;

    bool full = last_digit == 255;
    last_digit = 255; // Retry a complete frame after a failed transfer.
    if (full) {
        for (unsigned y = 0; y < 16; ++y)
            for (unsigned x = 0; x < 9; ++x)
                if (!tile(x, y, art_pixel(x, y))) return false;
    }
    for (unsigned y = 0; y < 5; ++y)
        for (unsigned x = 0; x < 3; ++x)
            if (!tile(x+3, y+11, (studio_DIGITS[layer][y] & (4u >> x)) ? 3 : 0)) return false;
    if (qp_surface_draw(lcd_surface, lcd, 0, 0, full) && qp_flush(lcd)) last_digit = layer;
    return false; // The vendor hook skips its default artwork and second flush.
}

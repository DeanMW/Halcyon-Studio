// SPDX-License-Identifier: GPL-2.0-or-later
#ifndef STUDIO_HOST_TEST
#    include "halcyon.h"
#    include "hlc_tft_display.h"
#endif
#include "studio_art.h"
#include <string.h>

_Static_assert(LCD_WIDTH == 135 && LCD_HEIGHT == 240, "Portrait Halcyon TFT only");
static uint8_t last_digit = 255;
enum { ART_CELLS = 99, ART_PIECE = 24, ART_PIECES = 13, ART_SIZE = ART_PIECE * ART_PIECES };
_Static_assert(ART_SIZE == ART_CELLS * 3 + 15, "Artwork geometry");
static uint8_t artwork[ART_SIZE], art_staged[ART_SIZE], art_parts;
static bool custom_art, art_loaded;
// Flash storage lives with the lighting profile in studio_profile.h.
extern bool studio_art_save(const uint8_t *art);
extern const uint8_t *studio_art_stored(void);

// 99 row-major HSV cells, then 15 zero bytes, in 13 pieces of 24. FE 54 HSA3,
// operation, piece, data. Operation 1 stages pieces in order, 2 shows them, 0 reads back.
// Operation 3 keeps the shown drawing for startup and needs an unlocked keyboard. 4 reads the
// kept copy. The physical layer digit stays outside the upload.
void studio_art_command(uint8_t *msg, uint8_t len) {
    if (len != 32 || memcmp(msg + 2, "HSA3", 4)) return;
    uint8_t op = msg[6], piece = msg[7];
    if (op == 0 && custom_art && piece < ART_PIECES) {
        memcpy(msg + 8, artwork + piece * ART_PIECE, ART_PIECE);
    } else if (op == 1 && piece < ART_PIECES) {
        if (piece == 0) art_parts = 0;
        if (piece != art_parts) { art_parts = 0; return; }
        memcpy(art_staged + piece * ART_PIECE, msg + 8, ART_PIECE);
        ++art_parts;
    } else if (op == 2) {
        bool ready = art_parts == ART_PIECES;
        art_parts = 0;
        for (unsigned i = ART_CELLS * 3; i < ART_SIZE; ++i) if (art_staged[i]) ready = false;
        if (!ready) return;
        if (!custom_art || memcmp(artwork, art_staged, ART_SIZE)) {
            memcpy(artwork, art_staged, ART_SIZE);
            custom_art = true;
            last_digit = 255;
        }
    } else if (op == 3) {
        if (!custom_art || !studio_art_save(artwork)) return;
    } else if (op == 4 && piece < ART_PIECES) {
        const uint8_t *kept = studio_art_stored();
        if (!kept) return;
        memcpy(msg + 8, kept + piece * ART_PIECE, ART_PIECE);
    } else return;
    msg[6] |= 0x80;
}

// Quantum Painter uses 8-bit HSV. Studio previews the corresponding RGB565.
static const uint8_t inks[][3] = {{156,168,38}, {242,132,237}, {114,163,205}, {26,47,255}};

static const uint8_t *art_pixel(unsigned x, unsigned y) {
    if (y >= 11) return inks[0];
    return custom_art ? artwork + (y * 9 + x) * 3 : inks[studio_LILY[y][x]];
}

static bool tile(unsigned x, unsigned y, const uint8_t *c) {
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
    if (!art_loaded) {
        art_loaded = true;
        const uint8_t *kept = studio_art_stored();
        if (kept && !custom_art) {
            memcpy(artwork, kept, ART_SIZE);
            custom_art = true;
        }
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
            if (!tile(x+3, y+11, (studio_DIGITS[layer][y] & (4u >> x)) ? inks[3] : inks[0])) return false;
    if (qp_surface_draw(lcd_surface, lcd, 0, 0, full) && qp_flush(lcd)) last_digit = layer;
    return false; // The vendor hook skips its default artwork and second flush.
}

// SPDX-License-Identifier: GPL-2.0-or-later
#include <stdbool.h>
#include <stdint.h>
#include <string.h>
#ifndef STUDIO_HOST_TEST
#    include QMK_KEYBOARD_H
#    include "transactions.h"
#    include "split_util.h"
#endif

// Only the USB half receives VialRGB direct packets. QMK already synchronizes
// the effect and brightness. Mirror the other half's 34 HSV values separately.
extern HSV g_direct_mode_colors[RGB_MATRIX_LED_COUNT];
enum { HALF = 34, CHUNK = 9, BLOCKS = (HALF + CHUNK - 1) / CHUNK };
typedef struct {
    uint8_t block;
    HSV colors[CHUNK];
} slice_t;
_Static_assert(RGB_MATRIX_LED_COUNT == HALF * 2, "Lily58 rev2 only");
_Static_assert(sizeof(HSV) == 3 && sizeof(slice_t) <= RPC_M2S_BUFFER_SIZE, "Split packet too large");

static uint8_t block_count(uint8_t block) {
    return block == BLOCKS - 1 ? HALF - block * CHUNK : CHUNK;
}

static void receive_slice(uint8_t len, const void *input, uint8_t reply_len, void *reply) {
    // Dedicated probe shape, separate from the colour packets.
    if (len == 4 && reply_len == 6) {
        uint8_t *response = reply;
        response[0] = 1;
        response[1] = is_keyboard_left();
        for (unsigned i = 0; i < 4; ++i) response[2+i] = ~((const uint8_t *)input)[i];
        return;
    }
    if (reply_len != 1) return;
    uint8_t *ack = reply;
    *ack = 0;
    if (len != sizeof(slice_t)) return;
    const slice_t *packet = input;
    if (packet->block >= BLOCKS) return;
    uint8_t count = block_count(packet->block);
    for (uint8_t i = 0; i < count; ++i)
        if (packet->colors[i].v > RGB_MATRIX_MAXIMUM_BRIGHTNESS) return;
    unsigned start = (is_keyboard_left() ? 0 : HALF) + packet->block * CHUNK;
    memcpy(g_direct_mode_colors + start, packet->colors, count * sizeof(HSV));
    *ack = packet->block + 1;
}

// Opt-in extension at byte 13 of the existing Vial keyboard ID reply.
void studio_capabilities(uint8_t *out) {
    memcpy(out, "HSRG", 4);
    out[4] = 1;
    out[5] = 0;
    if (!is_keyboard_master() || !is_transport_connected()) return;
    static uint32_t sequence;
    uint32_t challenge = timer_read32() + ++sequence;
    uint8_t response[6] = {0};
    if (!transaction_rpc_exec(STUDIO_RGB_SYNC, sizeof challenge, &challenge, sizeof response, response)) return;
    uint32_t answer;
    memcpy(&answer, response + 2, sizeof answer);
    if (response[0] == 1 && response[1] == !is_keyboard_left() && answer == ~challenge)
        out[5] = 1;
#ifdef STUDIO_PROFILE
    memcpy(out + 6, "HSP1", 4);
#endif
}

#ifdef STUDIO_PROFILE
#    include "studio_profile.h"
#endif

void keyboard_post_init_user(void) {
#ifdef STUDIO_PROFILE
    load_profile();
#endif
    transaction_register_rpc(STUDIO_RGB_SYNC, receive_slice);
}

void housekeeping_task_user(void) {
#ifdef STUDIO_PROFILE
    if (active && is_keyboard_master()) {
        if (rgb_matrix_get_mode() != RGB_MATRIX_VIALRGB_DIRECT) active = false;
        else if (overlay != ((layer_state & 2) != 0)) render_profile();
    }
#endif
    static HSV sent[HALF];
    static uint8_t valid, next;
    static uint32_t last, refreshed;
    if (!is_keyboard_master() || !rgb_matrix_is_enabled() ||
        rgb_matrix_get_mode() != RGB_MATRIX_VIALRGB_DIRECT || !is_transport_connected()) {
        valid = 0;
        return;
    }
    if (timer_elapsed32(last) < 8) return;
    last = timer_read32();
    // Refresh after a peer reset even if no disconnect was observed.
    if (timer_elapsed32(refreshed) >= 2000) {
        valid = 0;
        refreshed = last;
    }
    const HSV *remote = g_direct_mode_colors + (is_keyboard_left() ? HALF : 0);
    for (uint8_t i = 0; i < BLOCKS; ++i) {
        uint8_t block = next;
        next = (next + 1) % BLOCKS;
        unsigned offset = block * CHUNK;
        unsigned bytes = block_count(block) * sizeof(HSV);
        if ((valid & (1u << block)) && !memcmp(sent + offset, remote + offset, bytes)) continue;
        slice_t packet = {.block = block};
        memcpy(packet.colors, remote + offset, bytes);
        uint8_t ack = 0;
        if (transaction_rpc_exec(STUDIO_RGB_SYNC, sizeof(packet), &packet, 1, &ack) && ack == block + 1) {
            memcpy(sent + offset, packet.colors, bytes);
            valid |= 1u << block;
        } else {
            valid &= ~(1u << block);
        }
        break; // At most one split transaction per interval.
    }
}

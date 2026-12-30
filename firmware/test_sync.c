// SPDX-License-Identifier: GPL-2.0-or-later
// Host simulation: QMK services are mocked. The sender, receiver and patched
// Vial direct renderer are the same sources compiled into the UF2 files.
#include <assert.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#define STUDIO_HOST_TEST
#define RGB_MATRIX_LED_COUNT 68
#define RGB_MATRIX_MAXIMUM_BRIGHTNESS 128
#define RPC_M2S_BUFFER_SIZE 32
#define STUDIO_RGB_SYNC 1
#define RGB_MATRIX_VIALRGB_DIRECT 10
typedef struct { uint8_t h, s, v; } HSV;
HSV g_direct_mode_colors[68];
static HSV peer[68];
static bool left, connected, enabled, fail, lost_ack, stale;
static uint32_t now;
static unsigned sends;
static uint8_t mode;
static bool is_keyboard_left(void) { return left; }
static bool is_keyboard_master(void) { return true; }
static bool is_transport_connected(void) { return connected; }
static bool rgb_matrix_is_enabled(void) { return enabled; }
static uint8_t rgb_matrix_get_mode(void) { return mode; }
static uint32_t timer_read32(void) { return now; }
static uint32_t timer_elapsed32(uint32_t t) { return now - t; }

typedef void (*callback_t)(uint8_t, const void *, uint8_t, void *);
static callback_t receive;
static void transaction_register_rpc(int id, callback_t fn) {
    assert(id == STUDIO_RGB_SYNC);
    receive = fn;
}
static bool transaction_rpc_exec(int id, uint8_t len, const void *input, uint8_t n, void *reply) {
    assert(id == STUDIO_RGB_SYNC && len <= 32 && (n == 1 || n == 6));
    ++sends;
    if (fail) return false;
    static uint8_t previous[6];
    if (stale) { memcpy(reply, previous, n); return true; }
    HSV local[68];
    memcpy(local, g_direct_mode_colors, sizeof local);
    memcpy(g_direct_mode_colors, peer, sizeof peer);
    left = !left;
    receive(len, input, n, reply);
    left = !left;
    memcpy(peer, g_direct_mode_colors, sizeof peer);
    memcpy(g_direct_mode_colors, local, sizeof local);
    if (n == 6) memcpy(previous, reply, n);
    if (lost_ack) *(uint8_t *)reply = 0;
    return true;
}
#include "studio_sync.c"

#define VIALRGB_ENABLE
#define RGB_MATRIX_CUSTOM_EFFECT_IMPLS
#define RGB_MATRIX_EFFECT(name)
#define RGB_MATRIX_USE_LIMITS(lo, hi) uint8_t lo = params->start, hi = params->end
typedef struct { uint8_t start, end; } effect_params_t;
typedef struct { uint8_t r, g, b; } RGB;
static unsigned painted;
static RGB rgb_matrix_hsv_to_rgb(HSV hsv) { return (RGB){hsv.h, hsv.s, hsv.v}; }
static void rgb_matrix_set_color(uint8_t i, uint8_t r, uint8_t g, uint8_t b) {
    (void)r; (void)g; (void)b;
    assert(i / HALF == (left ? 0 : 1));
    painted++;
}
static bool rgb_matrix_check_finished_leds(uint8_t limit) { return limit < (left ? HALF : 68); }
#include "vialrgb_direct_anim.h"

static void tick(void) { now += 8; housekeeping_task_user(); }

static void exercise(bool usb_left) {
    left = usb_left;
    unsigned remote = left ? HALF : 0;
    connected = enabled = true;
    uint8_t caps[6];
    studio_capabilities(caps);
    assert(!memcmp(caps, "HSRG\1\1", 6));
    stale = true;
    studio_capabilities(caps);
    assert(!caps[5]);
    stale = false;
    lost_ack = true;
    studio_capabilities(caps);
    assert(!caps[5]);
    lost_ack = false;
    fail = true;
    studio_capabilities(caps);
    assert(!caps[5]);
    fail = false;
    connected = false;
    studio_capabilities(caps);
    assert(!caps[5]);
    connected = true;
    sends = 0;
    mode = 2;
    tick();
    assert(sends == 0);
    memset(peer, 0, sizeof peer);
    for (unsigned i = 0; i < 68; ++i) g_direct_mode_colors[i] = (HSV){i, 200, 80};
    mode = RGB_MATRIX_VIALRGB_DIRECT;
    for (int i = 0; i < 4; ++i) tick();
    assert(sends == 4);
    for (unsigned i = 0; i < 68; ++i) {
        if (i / HALF == remote / HALF) assert(peer[i].v == 80 && peer[i].h == i);
        else assert(peer[i].v == 0);
    }
    tick();
    assert(sends == 4);
    g_direct_mode_colors[remote + 33].v = 50;
    fail = true;
    tick();
    assert(peer[remote + 33].v == 80);
    fail = false;
    lost_ack = true;
    tick();
    lost_ack = false;
    tick();
    assert(sends == 7 && peer[remote + 33].v == 50);
    connected = false;
    tick();
    assert(sends == 7);
    connected = true;
    for (int i = 0; i < 4; ++i) tick();
    assert(sends == 11);
    memset(peer, 0, sizeof peer);
    now += 2000;
    for (int i = 0; i < 4; ++i) tick();
    assert(sends == 15 && peer[remote + 33].v == 50);
    enabled = false;
    tick();
    assert(sends == 15);

    unsigned start = left ? 0 : HALF;
    painted = 0;
    effect_params_t first = {start, start + 17}, last = {start + 17, start + HALF};
    assert(VIALRGB_DIRECT(&first));
    assert(!VIALRGB_DIRECT(&last));
    assert(painted == HALF);
}

int main(void) {
    keyboard_post_init_user();
    exercise(true);
    exercise(false);
    uint8_t ack = 1;
    slice_t bad = {.block = BLOCKS};
    receive(sizeof bad, &bad, 1, &ack);
    assert(!ack);
    bad.block = 0;
    bad.colors[0].v = 129;
    receive(sizeof bad, &bad, 1, &ack);
    assert(!ack);
    receive(sizeof bad - 1, &bad, 1, &ack);
    assert(!ack);
    puts("PASS: both USB orientations, rendering, changes, retries, reconnection and invalid packets");
}

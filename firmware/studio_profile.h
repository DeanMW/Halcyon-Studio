// SPDX-License-Identifier: GPL-2.0-or-later
// Included by studio_sync.c for the isolated profile build only.
#ifndef STUDIO_HOST_TEST
#    include "hardware/flash.h"
#    include "hardware/sync.h"
#    include "wear_leveling_rp2040_flash_config.h"
#    include "vial.h"
#    ifdef VIAL_INSECURE
#        error "Profile storage requires Vial locking"
#    endif
#    define SLOT_BASE (WEAR_LEVELING_RP2040_FLASH_BASE - 2 * FLASH_SECTOR_SIZE)
_Static_assert(SLOT_BASE == 0x1fc000 && FLASH_SECTOR_SIZE == 4096 && FLASH_PAGE_SIZE == 256, "Review flash layout");
static const uint8_t *slot(unsigned n) {
    return (const uint8_t *)(XIP_BASE + SLOT_BASE + n * FLASH_SECTOR_SIZE);
}
static void write_slot(unsigned n, const uint8_t *page) {
    uint32_t offset = SLOT_BASE + n * FLASH_SECTOR_SIZE;
    uint32_t irq = save_and_disable_interrupts();
    flash_range_erase(offset, FLASH_SECTOR_SIZE);
    flash_range_program(offset, page, FLASH_PAGE_SIZE);
    restore_interrupts(irq);
}
#endif

// 68 LED bytes in physical order, then brightness in quarter steps.
// Low nibble = base swatch (4 off), high = layer override (0 inherit, 1..4).
enum { PROFILE_SIZE = 69, PIECE = 23, CHECK = 8 + PROFILE_SIZE };
_Static_assert(RGB_MATRIX_LED_COUNT == 68 && PROFILE_SIZE == PIECE * 3, "Profile geometry");
static uint8_t saved[PROFILE_SIZE], staged[PROFILE_SIZE], parts;
static int current = -1;
static bool active, overlay;

static uint32_t checksum(const uint8_t *p, unsigned len) {
    uint32_t crc = 0xffffffffu;
    while (len--) {
        crc ^= *p++;
        for (int i = 0; i < 8; ++i) crc = (crc >> 1) ^ ((crc & 1) ? 0xedb88320u : 0);
    }
    return ~crc;
}
static uint32_t word(const uint8_t *p) {
    uint32_t v;
    memcpy(&v, p, 4);
    return v;
}
static bool valid_profile(const uint8_t *p) {
    if (p[68] < 1 || p[68] > 4) return false;
    for (unsigned i = 0; i < 68; ++i)
        if ((p[i] & 15) > 4 || (p[i] >> 4) > 4) return false;
    return true;
}
static bool valid_slot(const uint8_t *p) {
    return !memcmp(p, "HSP1", 4) && valid_profile(p + 8) && checksum(p, CHECK) == word(p + CHECK);
}
static void render_profile(void) {
    static const HSV tones[] = {{155,74,52}, {141,255,108}, {190,218,112}, {235,244,115}, {0,0,0}};
    overlay = (layer_state & 2) != 0;
    for (unsigned i = 0; i < 68; ++i) {
        uint8_t code = saved[i], alt = code >> 4;
        HSV color = tones[overlay && alt ? alt - 1 : code & 15];
        color.v = color.v * saved[68] / 4;
        g_direct_mode_colors[i] = color;
    }
}
bool studio_profile_active(void) { return active; }
void studio_profile_select(bool enable) {
    active = enable && current >= 0;
    if (active) {
        render_profile();
        rgb_matrix_enable_noeeprom();
        rgb_matrix_mode_noeeprom(RGB_MATRIX_VIALRGB_DIRECT);
    }
}
static void load_profile(void) {
    if (!is_keyboard_master()) return;
    current = valid_slot(slot(0)) ? 0 : -1;
    if (valid_slot(slot(1)) && (current < 0 || (int32_t)(word(slot(1)+4) - word(slot(0)+4)) > 0)) current = 1;
    if (current >= 0) memcpy(saved, slot(current)+8, PROFILE_SIZE);
    studio_profile_select(true);
}
// A sector belongs to Studio only if it is blank or contains just our
// record. A failed first write may leave only a prefix of its signature.
static bool available_slot(const uint8_t *p) {
    for (unsigned i = CHECK + 4; i < FLASH_SECTOR_SIZE; ++i)
        if (p[i] != 0xff) return false;
    if (!memcmp(p, "HSP1", 4)) return true;
    unsigned i = 0;
    while (i < 4 && p[i] == "HSP1"[i]) ++i;
    for (; i < CHECK + 4; ++i)
        if (p[i] != 0xff) return false;
    return true;
}
static bool commit_profile(void) {
    if (current >= 0 && !memcmp(saved, staged, PROFILE_SIZE)) return true;
    uint8_t page[256];
    memset(page, 0xff, sizeof page);
    uint32_t seq = current < 0 ? 1 : word(slot(current)+4) + 1;
    memcpy(page, "HSP1", 4);
    memcpy(page+4, &seq, 4);
    memcpy(page+8, staged, PROFILE_SIZE);
    uint32_t crc = checksum(page, CHECK);
    memcpy(page+CHECK, &crc, 4);
    int target = current == 0 ? 1 : 0;
    if (!available_slot(slot(target))) return false;
    write_slot(target, page);
    if (memcmp(slot(target), page, sizeof page)) return false;
    current = target;
    memcpy(saved, staged, PROFILE_SIZE);
    return true;
}

// FE 53 H S 1, operation, piece, status, reserved, 23 data bytes.
// Commit carries a CRC32 over all three pieces at byte 9.
void studio_profile_command(uint8_t *msg, uint8_t len) {
    if (len != 32 || memcmp(msg + 2, "HS\1", 3)) return;
    uint8_t op = msg[5], piece = msg[6];
    msg[7] = 0;
    if (op == 0 && piece < 3 && current >= 0) {
        memcpy(msg+9, saved + piece*PIECE, PIECE);
        msg[7] = 1;
        return;
    }
    if (!vial_unlocked || !is_keyboard_master() || !is_transport_connected()) { parts = 0; return; }
    if (op == 1 && piece < 3) {
        if (piece == 0) parts = 0;
        if (piece != parts) { parts = 0; return; }
        memcpy(staged + piece*PIECE, msg+9, PIECE);
        ++parts;
        msg[7] = 1;
    } else if (op == 2) {
        bool ready = parts == 3;
        parts = 0;
        if (!ready || !valid_profile(staged) || checksum(staged, PROFILE_SIZE) != word(msg+9)) return;
        if (!commit_profile()) return;
        studio_profile_select(true);
        msg[7] = 1;
    }
}

// SPDX-License-Identifier: GPL-2.0-or-later
// Included by studio_sync.c for the isolated profile build only.

// Two finished frames of 68 HSV values in physical LED order: base, then Layer 1.
// Studio applies brightness, switches and inheritance before sending. Six zero bytes pad the last piece.
enum { LEDS = 68, FRAME = LEDS * 3, PIECE = 23, PIECES = 18, PROFILE_SIZE = PIECE * PIECES, CHECK = 8 + PROFILE_SIZE, RECORD_ROOM = 512 };
_Static_assert(RGB_MATRIX_LED_COUNT == LEDS && PROFILE_SIZE == FRAME * 2 + 6 && CHECK + 4 <= RECORD_ROOM, "Profile geometry");
#ifndef STUDIO_HOST_TEST
#    include "hardware/flash.h"
#    include "hardware/sync.h"
#    include "wear_leveling_rp2040_flash_config.h"
#    include "vial.h"
#    ifdef VIAL_INSECURE
#        error "Profile storage requires Vial locking"
#    endif
// Four sectors: 0-1 hold the drawing, 2-3 the lighting that earlier builds already use.
#    define SLOT_BASE (WEAR_LEVELING_RP2040_FLASH_BASE - 4 * FLASH_SECTOR_SIZE)
_Static_assert(SLOT_BASE == 0x1fa000 && FLASH_SECTOR_SIZE == 4096 && FLASH_PAGE_SIZE == 256, "Review flash layout");
static const uint8_t *sector(unsigned n) {
    return (const uint8_t *)(XIP_BASE + SLOT_BASE + n * FLASH_SECTOR_SIZE);
}
static void write_sector(unsigned n, const uint8_t *page) {
    uint32_t offset = SLOT_BASE + n * FLASH_SECTOR_SIZE;
    uint32_t irq = save_and_disable_interrupts();
    flash_range_erase(offset, FLASH_SECTOR_SIZE);
    flash_range_program(offset, page, RECORD_ROOM);
    restore_interrupts(irq);
}
#endif

enum { ART_SLOTS = 0, LIGHT_SLOTS = 2 };
static const uint8_t *slot(unsigned n) { return sector(LIGHT_SLOTS + n); }
static void write_slot(unsigned n, const uint8_t *page) { write_sector(LIGHT_SLOTS + n, page); }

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
    for (unsigned i = 2; i < FRAME * 2; i += 3)
        if (p[i] > RGB_MATRIX_MAXIMUM_BRIGHTNESS) return false;
    for (unsigned i = FRAME * 2; i < PROFILE_SIZE; ++i)
        if (p[i]) return false;
    return true;
}
// Version 1 records hold four swatches. Low nibble = base (4 off), high = layer
// override (0 inherit), then brightness in quarter steps. Read only.
enum { OLD_SIZE = 69 };
static bool old_slot(const uint8_t *p) {
    if (memcmp(p, "HSP1", 4) || checksum(p, 8 + OLD_SIZE) != word(p + 8 + OLD_SIZE)) return false;
    if (p[8 + LEDS] < 1 || p[8 + LEDS] > 4) return false;
    for (unsigned i = 8; i < 8 + LEDS; ++i)
        if ((p[i] & 15) > 4 || (p[i] >> 4) > 4) return false;
    return true;
}
static void read_slot(const uint8_t *p, uint8_t *out) {
    static const uint8_t tones[5][3] = {{155,74,52}, {141,255,108}, {190,218,112}, {235,244,115}, {0,0,0}};
    if (p[3] == '2') { memcpy(out, p + 8, PROFILE_SIZE); return; }
    memset(out, 0, PROFILE_SIZE);
    for (unsigned i = 0; i < LEDS * 2; ++i) {
        uint8_t code = p[8 + i % LEDS], alt = code >> 4;
        memcpy(out + i * 3, tones[i >= LEDS && alt ? alt - 1 : code & 15], 3);
        out[i * 3 + 2] = out[i * 3 + 2] * p[8 + LEDS] / 4;
    }
}
static bool valid_slot(const uint8_t *p) {
    if (old_slot(p)) return true;
    return !memcmp(p, "HSP2", 4) && valid_profile(p + 8) && checksum(p, CHECK) == word(p + CHECK);
}
static void render_profile(void) {
    overlay = (layer_state & 2) != 0;
    const uint8_t *p = saved + (overlay ? FRAME : 0);
    for (unsigned i = 0; i < LEDS; ++i, p += 3) g_direct_mode_colors[i] = (HSV){p[0], p[1], p[2]};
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
    if (current >= 0) read_slot(slot(current), saved);
    studio_profile_select(true);
}
// A sector belongs to Studio only if it is blank or contains just our
// record. A failed first write may leave only a prefix of its signature.
static bool available_slot(const uint8_t *p) {
    for (unsigned i = CHECK + 4; i < FLASH_SECTOR_SIZE; ++i)
        if (p[i] != 0xff) return false;
    if (!memcmp(p, "HSP2", 4)) return true;
    if (!memcmp(p, "HSP1", 4)) {
        for (unsigned i = 8 + OLD_SIZE + 4; i < CHECK + 4; ++i)
            if (p[i] != 0xff) return false;
        return true;
    }
    unsigned i = 0;
    while (i < 3 && p[i] == "HSP"[i]) ++i;
    for (; i < CHECK + 4; ++i)
        if (p[i] != 0xff) return false;
    return true;
}
static bool commit_profile(void) {
    if (current >= 0 && !memcmp(saved, staged, PROFILE_SIZE)) return true;
    static uint8_t page[RECORD_ROOM];
    memset(page, 0xff, sizeof page);
    uint32_t seq = current < 0 ? 1 : word(slot(current)+4) + 1;
    memcpy(page, "HSP2", 4);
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

// FE 53 H S 2, operation, piece, status, reserved, 23 data bytes.
// Commit carries a CRC32 over all 18 pieces at byte 9.
void studio_profile_command(uint8_t *msg, uint8_t len) {
    if (len != 32 || memcmp(msg + 2, "HS\2", 3)) return;
    uint8_t op = msg[5], piece = msg[6];
    msg[7] = 0;
    if (op == 0 && piece < PIECES && current >= 0) {
        memcpy(msg+9, saved + piece*PIECE, PIECE);
        msg[7] = 1;
        return;
    }
    if (!vial_unlocked || !is_keyboard_master() || !is_transport_connected()) { parts = 0; return; }
    if (op == 1 && piece < PIECES) {
        if (piece == 0) parts = 0;
        if (piece != parts) { parts = 0; return; }
        memcpy(staged + piece*PIECE, msg+9, PIECE);
        ++parts;
        msg[7] = 1;
    } else if (op == 2) {
        bool ready = parts == PIECES;
        parts = 0;
        if (!ready || !valid_profile(staged) || checksum(staged, PROFILE_SIZE) != word(msg+9)) return;
        if (!commit_profile()) return;
        studio_profile_select(true);
        msg[7] = 1;
    }
}

// The startup drawing: HSPA, a 32-bit sequence number, the display's 312 artwork
// bytes and CRC32. Two sectors alternate, so an interrupted save keeps the old one.
enum { ART_BYTES = 312, ART_CHECK = 8 + ART_BYTES };
_Static_assert(ART_CHECK + 4 <= RECORD_ROOM, "Artwork record");
static bool valid_art(const uint8_t *p) {
    return !memcmp(p, "HSPA", 4) && checksum(p, ART_CHECK) == word(p + ART_CHECK);
}
static int newest_art(void) {
    const uint8_t *a = sector(ART_SLOTS), *b = sector(ART_SLOTS + 1);
    if (!valid_art(b)) return valid_art(a) ? 0 : -1;
    return !valid_art(a) || (int32_t)(word(b + 4) - word(a + 4)) > 0 ? 1 : 0;
}
const uint8_t *studio_art_stored(void) {
    int n = newest_art();
    return n < 0 ? NULL : sector(ART_SLOTS + n) + 8;
}
// Write only to a sector that is blank or holds nothing but our own record.
static bool available_art(const uint8_t *p) {
    unsigned i = ART_CHECK + 4;
    for (; i < FLASH_SECTOR_SIZE; ++i) if (p[i] != 0xff) return false;
    if (!memcmp(p, "HSPA", 4)) return true;
    for (i = 0; i < 4 && p[i] == "HSPA"[i]; ++i) {}
    for (; i < ART_CHECK + 4; ++i) if (p[i] != 0xff) return false;
    return true;
}
bool studio_art_save(const uint8_t *art) {
    if (!vial_unlocked || !is_keyboard_master()) return false;
    int n = newest_art();
    if (n >= 0 && !memcmp(sector(ART_SLOTS + n) + 8, art, ART_BYTES)) return true;
    static uint8_t page[RECORD_ROOM];
    memset(page, 0xff, sizeof page);
    uint32_t seq = n < 0 ? 1 : word(sector(ART_SLOTS + n) + 4) + 1;
    memcpy(page, "HSPA", 4);
    memcpy(page + 4, &seq, 4);
    memcpy(page + 8, art, ART_BYTES);
    uint32_t crc = checksum(page, ART_CHECK);
    memcpy(page + ART_CHECK, &crc, 4);
    unsigned target = ART_SLOTS + (n == 0);
    if (!available_art(sector(target))) return false;
    write_sector(target, page);
    return !memcmp(sector(target), page, sizeof page);
}

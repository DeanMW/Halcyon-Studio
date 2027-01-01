#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-3.0-or-later
# Build only. This script never flashes or accesses a keyboard.
set -euo pipefail
: "${QMK_HOME:?Set QMK_HOME to a Vial-QMK checkout}"
: "${QMK_USERSPACE:?Set QMK_USERSPACE to splitkb qmk_userspace}"
root=$(cd "$QMK_HOME" && pwd)
QMK_USERSPACE=$(cd "$QMK_USERSPACE" && pwd)
export QMK_USERSPACE
here=$(cd "$(dirname "$0")" && pwd)
target=splitkb/halcyon/lily58/rev2
mode=${1:-baseline}
case "$mode" in
    baseline) ;;
    sync|profile|display)
        # Work only in a copy. Both halves must have matching transaction IDs.
        work=$(mktemp -d)
        echo "Isolated $mode build: $work"
        rsync -a --exclude=.git --exclude=.build --exclude='*.uf2' "$root/" "$work/vial/"
        rsync -a --exclude=.git --exclude='*.uf2' "$QMK_USERSPACE/" "$work/userspace/"
        export QMK_USERSPACE="$work/userspace" QMK_HOME="$work/vial"
        root=$QMK_HOME
        keymap="$QMK_USERSPACE/keyboards/splitkb/halcyon/lily58/keymaps/vial_hlc"
        cp "$here/studio_sync.c" "$keymap/"
        vial="$root/quantum/vial.c"
        sed -i '/case vial_get_keyboard_id: {/a\            bool studio_probe = length >= 23 \&\& msg[2] == 0xa7;
            /msg\[12\] = 1;/a\            extern void studio_capabilities(uint8_t *); if (studio_probe) studio_capabilities(msg + 13);
        ' "$vial"
        if [[ $mode == profile || $mode == display ]]; then
            cp "$here/studio_profile.h" "$keymap/"
            printf '\n#define STUDIO_PROFILE\n' >> "$keymap/config.h"
            gcc -std=c11 -Wall -Wextra -Werror "$here/test_profile.c" -o "$work/test_profile"
            "$work/test_profile"
            sed -i '/case vial_get_keyboard_id: {/i\        case 0x53: { extern void studio_profile_command(uint8_t *, uint8_t); studio_profile_command(msg, length); break; }
            ' "$vial"
            sed -i '/static uint16_t get_mode(void) {/a\    extern bool studio_profile_active(void); if (studio_profile_active()) return 0x7ffe;
                /static void set_mode(uint16_t mode) {/a\    extern void studio_profile_select(bool); studio_profile_select(mode == 0x7ffe); if (mode == 0x7ffe) return;
            ' "$root/quantum/vialrgb.c"
        fi
        if [[ $mode == display ]]; then
            # Vial discards stored keys when this normally random ID changes. Keep the ID
            # installed on the left half. Choose a new one if the EEPROM layout ever changes.
            grep -Fq 'random.randrange' "$root/util/build_id.py"
            printf 'print("#define BUILD_ID ((uint32_t)0x008259AD)")\n' > "$root/util/build_id.py"
            sed -i '/case vial_get_keyboard_id: {/i\        case 0x54: { extern void studio_art_command(uint8_t *, uint8_t); studio_art_command(msg, length); break; }
                /studio_capabilities(msg + 13);/a\            if (studio_probe \&\& length >= 27) memcpy(msg + 23, "HSA3", 4);
            ' "$vial"
            tft="$QMK_USERSPACE/users/halcyon_modules/splitkb/hlc_tft_display"
            python3 "$here/display_art.py" "$tft/studio_art.h"
            cp "$here/studio_display.c" "$tft/"
            gcc -std=c11 -Wall -Wextra -Werror -I"$tft" "$here/test_display.c" -o "$work/test_display"
            "$work/test_display"
            printf '\nSRC += $(USER_PATH)/splitkb/hlc_tft_display/studio_display.c\n' >> "$tft/rules.mk"
        fi
        # The left render range ends at 34. Waiting for all 68 prevents flushing.
        effect="$root/quantum/rgb_matrix/animations/vialrgb_direct_anim.h"
        grep -Fq 'return led_max < RGB_MATRIX_LED_COUNT;' "$effect"
        sed -i 's/return led_max < RGB_MATRIX_LED_COUNT;/return rgb_matrix_check_finished_leds(led_max);/' "$effect"
        grep -Fq 'return rgb_matrix_check_finished_leds(led_max);' "$effect"
        gcc -std=c11 -Wall -Wextra -Werror -I"$(dirname "$effect")" "$here/test_sync.c" -o "$work/test_sync"
        "$work/test_sync"
        printf '\n#define SPLIT_TRANSACTION_IDS_USER STUDIO_RGB_SYNC\n' >> "$keymap/config.h"
        printf '\nSRC += studio_sync.c\n' >> "$keymap/rules.mk"
        ;;
    *) echo "Use baseline, sync, profile or display" >&2; exit 2 ;;
esac
cd "$root"
for module in TFT_DISPLAY ENCODER ENCODER_REV2; do
    if [[ $mode == display && $module != TFT_DISPLAY ]]; then continue; fi
    name="${mode}_${module}"
    qmk compile -j 4 -kb "$target" -km vial_hlc -e "HLC_$module=1" \
        -e VERSION_H_FLAGS=--skip-git -e "TARGET=$name"
    elf=".build/$name.elf"
    test -s "$name.uf2"
    symbols=$(arm-none-eabi-nm "$elf")
    require_symbol() {
        grep -Eq " [TBR] $1$" <<<"$symbols" || { echo "Missing $1 in $elf" >&2; exit 1; }
    }
    require_symbol VIALRGB_DIRECT
    require_symbol g_direct_mode_colors
    require_symbol module_sync_slave_handler
    require_symbol vialrgb_get_value
    if [[ $mode != baseline ]]; then
        require_symbol studio_capabilities
        require_symbol keyboard_post_init_user
        require_symbol housekeeping_task_user
    fi
    if [[ $module == TFT_DISPLAY ]]; then
        require_symbol qp_st7789_make_spi_device
        if [[ $mode == display ]]; then
            grep -Fq '#define BUILD_ID ((uint32_t)0x008259AD)' ".build/obj_$name/src/version.h"
            require_symbol studio_art_command
            require_symbol display_module_housekeeping_task_user
            require_symbol suspend_wakeup_init_user
        fi
    else
        require_symbol encoder_map
    fi
    if [[ $mode == profile || $mode == display ]]; then
        require_symbol studio_profile_command
        require_symbol studio_profile_active
        # Reject any image reaching the drawing and lighting sectors.
        end=$(arm-none-eabi-objdump -h "$elf" | awk '$5 ~ /^10/ && /[0-9]/ {print $5, $3}' | while read -r addr size; do echo $((16#$addr + 16#$size)); done | sort -n | tail -1)
        [[ -n $end && $end -le $((0x101fa000)) ]]
    fi
    arm-none-eabi-size "$elf"
    sha256sum "$name.uf2"
done

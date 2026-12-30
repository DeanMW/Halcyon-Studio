#!/usr/bin/env bash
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
    sync)
        # Work only in a copy. Both halves must have matching transaction IDs.
        work=$(mktemp -d)
        echo "Isolated sync build: $work"
        rsync -a --exclude=.git --exclude=.build --exclude='*.uf2' "$root/" "$work/vial/"
        rsync -a --exclude=.git --exclude='*.uf2' "$QMK_USERSPACE/" "$work/userspace/"
        export QMK_USERSPACE="$work/userspace" QMK_HOME="$work/vial"
        root=$QMK_HOME
        keymap="$QMK_USERSPACE/keyboards/splitkb/halcyon/lily58/keymaps/vial_hlc"
        cp "$here/studio_sync.c" "$keymap/"
        vial="$root/quantum/vial.c"
        sed -i '/case vial_get_keyboard_id: {/a\            bool studio_probe = length >= 19 \&\& msg[2] == 0xa7;
            /msg\[12\] = 1;/a\            extern void studio_capabilities(uint8_t *); if (studio_probe) studio_capabilities(msg + 13);
        ' "$vial"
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
    *) echo "Use baseline or sync" >&2; exit 2 ;;
esac
cd "$root"
for module in TFT_DISPLAY ENCODER ENCODER_REV2; do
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
    if [[ $mode == sync ]]; then
        require_symbol studio_capabilities
        require_symbol keyboard_post_init_user
        require_symbol housekeeping_task_user
    fi
    if [[ $module == TFT_DISPLAY ]]; then
        require_symbol qp_st7789_make_spi_device
    else
        require_symbol encoder_map
    fi
    arm-none-eabi-size "$elf"
    sha256sum "$name.uf2"
done

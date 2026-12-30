#!/usr/bin/env bash
# Build only. This script never flashes or accesses a keyboard.
set -euo pipefail
: "${QMK_HOME:?Set QMK_HOME to a Vial-QMK checkout}"
: "${QMK_USERSPACE:?Set QMK_USERSPACE to splitkb qmk_userspace}"
root=$(cd "$QMK_HOME" && pwd)
export QMK_USERSPACE=$(cd "$QMK_USERSPACE" && pwd)
target=splitkb/halcyon/lily58/rev2
cd "$root"
for module in TFT_DISPLAY ENCODER ENCODER_REV2; do
    name="baseline_${module}"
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
    if [[ $module == TFT_DISPLAY ]]; then
        require_symbol qp_st7789_make_spi_device
    else
        require_symbol encoder_map
    fi
    arm-none-eabi-size "$elf"
    sha256sum "$name.uf2"
done

#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-3.0-or-later
# Offline by default. Never access a keyboard or replace existing backups.
set -euo pipefail
cd "$(dirname "$0")/.."
dest=.tools/recovery
url=https://canary.composer.splitkb.com/firmware
case ${1:-check} in
    check) ;;
    download) mkdir -p "$dest" ;;
    *) echo "Use check or download" >&2; exit 2 ;;
esac
verify() {
    local side=$1 name=splitkb_halcyon_lily58_rev2_vial_hlc_$2.uf2 hash=$3
    local path="$dest/$name"
    if [[ $action == download && ! -e $path ]]; then
        local tmp
        tmp=$(mktemp "$dest/.download.XXXXXX")
        trap "rm -f -- '${tmp}'" EXIT
        curl -fsS "$url/$name" -o "$tmp"
        printf '%s  %s\n' "$hash" "$tmp" | sha256sum --check --status
        mv -n "$tmp" "$path"
        trap - EXIT
    fi
    printf '%s  %s\n' "$hash" "$path" | sha256sum --check
    echo "$side verified"
}
action=${1:-check}
verify Left display 336005de8bcb8a6ca6328ac29b1a378bf6831da9ae0b37cb147c1ac49e49ff85
verify Right encoder_rev2 f78602b1a8e2bafa462af696560c3f3f107281ea3aec2ffe998efc4ac34d5b43

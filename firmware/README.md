# Lily58 rev2 firmware

[Home](../README.md) · [Context](../docs/context.md) · [Log](../docs/log.md)

Custom firmware for Studio's lighting and display features, based on splitkb's Vial-compatible sources. Each half needs the build for its own module. The owner has a TFT display on the left with USB, and a Rev 2 encoder on the right. Keep local builds separate from vendor recovery files.

## Installed builds

The left half runs **art-v3**. The right half runs the **profile-guarded** encoder build and has not needed an update since. Images are private, under `.tools/experimental`.

| Left build | Adds | Status |
| --- | --- | --- |
| art-v3 | Startup drawing | Installed |
| art-v2 | Full-colour drawings. First build with the ID pinned, reusing the one in rgb-v1 | Replaced. Safe to go back to |
| rgb-v1 | Any lighting colour, onboard format 2 | Replaced |
| art-v1 | Four-colour drawings | Replaced |
| display-v1 | Lily and live layer digit | Replaced |
| profile-guarded | Onboard lighting, format 1 | Replaced on the left. The right half uses its encoder image |
| sync-v1 | Live per-key colour on both halves | Replaced |

| Left image | SHA-256 | Ends at |
| --- | --- | --- |
| art-v3 | `f9db5da82258841918f6507a76acbee3c383681fdda4e1102f742f7fbd1bdac7` | 0x1001b000 |
| art-v2 | `d4ad1bd0ba16bb4a9640c1feb8157075c126b0fb294369091bd07ab29ea94739` | 0x1001ae00 |
| rgb-v1 | `36b71574271024d0b6110d7fdeaf5db8bd98b96a47938e8e23c40105eb98f825` | 0x1001ae00 |
| art-v1 | `e1ff525f0f004d7a3172687d45ff990a3a74d514e820350ffdf13602e8cf9048` | 0x1001ad00 |
| display-v1 | `6b8479366fce6680b3b4a55540d401b2d72e6630b4d897124c8abf8b8cf33674` | 0x1001ac00 |

Builds before rgb-v1 cannot read lighting saved in format 2. They also have a different build ID, so expect going back to them to reset key bindings.

## Update the left half

1. Save a current key backup and a Studio project, then close Studio and Vial.
2. Check the image against its SHA-256 above.
3. Keep USB in the left half and double-tap its reset button. Check that `RPI-RP2` is the only bootloader drive.
4. Copy the left display image to it. The keyboard restarts by itself.
5. Run `.\studio\studio.exe --inspect`. If the other half is unverified, unplug USB, wait a few seconds and reconnect it on the left.
6. Run `.\studio\studio.exe --compare-layout` with your backup. If anything differs, open the backup in Studio and choose **Save to keyboard** on the Keys page.
7. Check typing on both halves, layers, lighting, the display and the encoder.

Studio never flashes firmware itself.

### Keeping key bindings across updates

Vial gives each build a random ID and resets the stored keymap, encoder and macros when that ID changes. That explains the bindings reset by earlier updates. Display builds now pin the ID to 0x008259AD, and the build fails if it is missing. All bindings survived the art-v2 and art-v3 updates. Pick a new ID whenever the EEPROM layout changes, because old data would then be misread. Keep a backup before every update.

## Reproduce the baseline

Use the following source revisions and their matching submodules. Keep source and build paths free of spaces. Run the script with Bash from Linux or WSL.

- [Vial-QMK dd43959](https://github.com/vial-kb/vial-qmk/tree/dd43959ae5c08d8a28d38a1acf7b04e86b14a344)
- [splitkb userspace d8a1720](https://github.com/splitkb/qmk_userspace/tree/d8a17207b4c3829aded546e235e210b4648bc50c)

Tested with QMK CLI 1.2.0 and GNU Arm 13.2.1, including Newlib. The QMK CLI supplies external keymap paths. Plain make produced identical binaries without Vial in this setup. Check the ELF symbols before accepting a build.

~~~bash
export QMK_HOME=/path/to/vial-qmk
export QMK_USERSPACE=/path/to/qmk_userspace
bash firmware/build.sh
~~~

UF2 outputs are placed in the QMK source folder. The script checks required symbols, reports size and prints a checksum per artifact. Except for display builds, Vial generates a random build ID, so checksums identify individual builds. Compare functional settings and symbols across rebuilds.

## Per-key lighting sync

With the same environment, host GCC and rsync installed, run `bash firmware/build.sh sync`. The printed temporary directory holds isolated source copies, the host test and the three images under `vial/sync_*.uf2`. Keep the desired artifacts before temporary storage expires.

The [direct effect](https://github.com/vial-kb/vial-qmk/blob/dd43959ae5c08d8a28d38a1acf7b04e86b14a344/quantum/rgb_matrix/animations/vialrgb_direct_anim.h) waits for LED limit 68. QMK ends the left render range at 34. The script patches the copy to use QMK's split completion check. The USB controller also sends the other controller its own 34 HSV values in four acknowledged blocks. Only direct mode sends these packets, at most one every 8 ms. Unchanged blocks are skipped until reconnection or a two-second refresh.

The host test runs the patched effect and sync code with simulated QMK services. It covers both USB orientations, render completion, retries, unchanged colours, invalid input and recovery. The owner has confirmed live per-key colours on both halves. Both controllers need compatible transaction IDs.

## Read-only compatibility probe

Studio's inspector sets byte 2 of the Vial keyboard ID request to 0xa7. Only this request extends the standard reply. Bytes 13 through 18 contain ASCII HSRG, version 1 and a peer flag. A four-byte challenge on the existing Studio RPC requires a six-byte reply with version 1, the opposite side and the bitwise complement of the challenge. The peer flag stays zero on failure. This checks protocol compatibility at inspection time. It does not authenticate firmware, identify installed modules or prove physical lighting works. Studio rechecks on the same connection before each live preview.

## Vendor recovery

Run `bash firmware/recovery.sh` from the repository root in WSL to check the private local copies in `.tools/recovery/`. Use `bash firmware/recovery.sh download` to fetch missing files from the [Firmware Finder](https://splitkb.com/fw). The script checks SHA-256 against the files originally downloaded. If the vendor changes a file, review the [manifest](https://canary.composer.splitkb.com/firmware/firmware.json) before updating the pins.

Both wired Vial images use the [vendor keymap revision 2649a65](https://github.com/splitkb/qmk_userspace/tree/2649a65d3d7b87e9c3b76457f156abe888454898). These are default builds. The exact build originally installed is unknown. Keep a current private Vial export and record lighting separately before changing firmware.

| Half | Vendor file |
| --- | --- |
| Left display, normally USB | splitkb_halcyon_lily58_rev2_vial_hlc_display.uf2 |
| Right encoder Rev 2 | splitkb_halcyon_lily58_rev2_vial_hlc_encoder_rev2.uf2 |

For intentional recovery only, close configurators and connect one controller directly over USB. [Double-tap its reset button](https://docs.splitkb.com/product-guides/halcyon-series/using/using-wired) to enter the bootloader. If needed, hold Boot while plugging in USB. Check for `RPI-RP2` and [copy the corresponding vendor file](https://docs.splitkb.com/product-guides/halcyon-series/build-guide/wired/firmware) to it. Wait for automatic disconnection and reboot. Repeat with the other half over USB. Reconnect USB on the left. Compare against the private backup before restoring settings. Check typing, layers, display, encoder press and direction, lights and reconnect. Physical recovery remains untested.

## Windows hardware trial

This procedure was written for the first sync and profile installs. For later left-half updates use [the steps above](#update-the-left-half).

Close Vial and Studio. From the project root run `.\firmware\trial.ps1`. Supply `-Layout 'path to backup.vil'` for another private export. The check reads the keyboard and compares main keys, plus the right encoder on Studio firmware. It also checks the backup UID and encoder layer count. It cannot compare macros, advanced settings or lighting. Record those separately. The pinned hashes identify this local trial only. A fresh build has a new build ID.

The trial files are under `.tools\experimental\sync-v1\`. The left display uses `sync_TFT_DISPLAY.uf2` and the right encoder uses `sync_ENCODER_REV2.uf2`. Keep both vendor recovery files available. The script never enters bootloader mode or copies firmware.

After installing both halves, reconnect USB on the left. Run `.\firmware\trial.ps1 -AfterInstall`. If it fails, stop before previewing. Check typing on both halves, layer keys, display, encoder rotation and press. In Studio set two different colours on opposite halves and turn on **Live preview**. Check both keys, the ten underglow LEDs and typing. Turn it off and verify restoration. Repeat with normal window close. Record any differences before proceeding to persistence tests.

### Layout compatibility after the trial

Studio sync v1 uses a 10 by 11 matrix. The original installed firmware used 12 by 6. Studio opens both, preserving the imported shape when editing. For Vial restoration, match the export shape to the firmware. The [installation log](../docs/log.md#studio-sync-v1-installed) records the verified conversion. Check the target layout before loading any backup even when the keyboard UID matches.

## Studio sync v1 storage budget

The installed display and Rev 2 encoder builds have identical logical EEPROM boundaries. These values come from compiling the pinned nvm_dynamic_keymap.c with each variant's cflags.txt and inspecting the resulting constants. Addresses are decimal and inclusive.

| Bytes | Purpose |
| --- | --- |
| 0-36 | QMK configuration |
| 37-40 | VIA magic and layout options |
| 41-3120 | Dynamic keymap, encoders and Vial settings |
| 3121-4095 | 975 bytes reserved for macros |

No logical EEPROM bytes are unallocated. This does not measure free physical flash. Increasing EECONFIG_USER_DATA_SIZE moves the VIA configuration and subsequent data. Reducing DYNAMIC_KEYMAP_EEPROM_MAX_ADDR would reduce macro capacity. Before changing either, check migration with populated macros and confirm that readback, rollback and power loss preserve existing bindings and settings. Startup lighting and drawings use separate flash sectors instead.

## Onboard lighting

Run `bash firmware/build.sh profile` with the same environment as sync. Both module builds target 2 MiB. The two 4 KiB sectors at offsets 0x1fc000 and 0x1fd000 hold alternating records. QMK wear leveling occupies 0x1fe000 through 0x1fffff. No logical EEPROM ranges change. Only the USB controller stores the profile. Keep USB on the left. The existing split transport sends the resulting colours to the other half.

Format 2 (HSP2) stores two finished frames of 68 HSV values in physical LED order: base, then Layer 1. Studio applies brightness, switches and inheritance before sending. A record is HSP2, a 32-bit sequence number, 408 colour bytes, six zero bytes and CRC32. It spans two 256-byte flash pages. Values above the 128 brightness limit are rejected. Layer 1 takes effect while its bit is set. The previous valid record survives an interrupted replacement. The firmware skips identical saves.

The extended Vial ID response advertises HSP2 at offset 19. Profile reports use FE 53 48 53 02, operation, piece, status, reserved and 23 data bytes. Operation 0 reads, 1 stages pieces 0-17 in order and 2 commits the staged bytes after checking their little-endian CRC32 at offset 9. Status 1 means success. Writes require an unlocked, connected controller. VialRGB mode 0x7ffe represents the active profile so temporary previews can restore it.

Format 1 (HSP1) is used by profile-guarded, display-v1 and art-v1. It stored 68 swatch bytes (low nibble base 0-4, high nibble Layer 1 override 0-4) and one brightness byte in quarter steps, using report version 01 and three pieces. Format 2 firmware still displays an existing format 1 record until the next save. Going back is one way: format 1 firmware ignores HSP2 records and will not overwrite them, so after new saves it starts without onboard lighting and may refuse to store any. Key bindings are unaffected.

### Guarded profile trial

[splitkb's wired controller specification](https://splitkb.com/collections/keyboard-parts/products/wired-halcyon-controller) lists 128 Mbit (16 MB) flash. The pinned QMK configuration addresses 2 MiB. The vendor rating is not a measurement of an individual unit. Before erasing a sector the guarded build checks the unused bytes are blank and the record area is blank, marked HSP1 or HSP2, or contains only a partial signature. Unexpected contents block the write.

Use `.\firmware\trial.ps1 -Layout .tools\sync-readback.vil -CheckProfileImages -AfterInstall` on the existing sync pair. The two guarded images are under `.tools\experimental\profile-guarded`. After a profile installation run `.\firmware\trial.ps1 -Layout .tools\sync-readback.vil -RequireProfile` on left USB. This checks both peers for sync and the USB controller for profile support. It does not establish that the peer also has profile storage or that a profile survives a power cycle.

## Left display

Use the profile build environment and Python 3, then run `bash firmware/build.sh display`. This produces only the left TFT image. It retains the onboard lighting and sync code. The right encoder stays on its current build. The generator reads Studio's indexed lily and digit tables. Quantum Painter draws the portrait image once and updates the 45 by 75 digit region on changes to the highest active layer. Wake and transfer failures trigger full repaint. The default vendor screen including lock indicators is replaced in this build. Rotation is only simulated in Studio. Redraw after sleep and wake has not been checked on the keyboard.

### Temporary artwork transfer

This describes art-v2. art-v3 works the same way with the tag HSA3. The build advertises HSA2 at byte 23 of the extended Vial ID. A 32-byte report is FE 54, ASCII HSA2, operation, piece and 24 data bytes. Operation 1 stages pieces 0-12 in order, 2 shows the staged drawing and 0 reads it back. The 312 bytes are 99 row-major HSV cells and 15 zero bytes. Bit 7 of the operation acknowledges success. An interrupted upload never reaches the screen. Studio compares every byte after sending. The live digit stays independent and the startup picture returns after power loss.

The art-v1 and rgb-v1 builds advertise HSA1. Their operation (1 to replace, 0 to read) is followed by 99 cells of 2-bit ink numbers, four per byte, low pair first, with the last two bits zero.

### Startup drawing

The art-v3 build advertises HSA3 and uses that tag in its reports. Operations 0-2 are unchanged. Operation 3 keeps the shown drawing for startup and is refused while the keyboard is locked. Operation 4 reads the kept copy by piece. Studio sends, shows, keeps, reads both copies back and locks the keyboard again.

A record is HSPA, a 32-bit sequence number, the 312 artwork bytes and CRC32. Two 4 KiB sectors at 0x1fa000 and 0x1fb000 alternate, directly below the lighting sectors, which have not moved. The previous drawing survives an interrupted save. Sectors with unexpected contents are never erased. Identical saves are skipped. Without a valid record the lily is shown. The build now rejects images reaching 0x1fa000. Going back to art-v2 is safe because it ignores the drawing sectors.

## Licence and publishing images

Files here use the [GNU GPL, version 3 or later](LICENSE). Images combine them with QMK, Vial and splitkb code under GPL version 2 or later, and with ChibiOS parts under GPL version 3.

No images are published yet. Before publishing one:

1. Attach the complete matching source with each release: the exact Vial and splitkb revisions, their submodules, and this folder.
2. Check the licence of the Retron2000 font in splitkb's display module, or leave it out of the build.
3. Include the GPL text, SHA-256 values and the supported module combination.

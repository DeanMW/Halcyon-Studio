# Lily58 rev2 firmware experiments

Build only. The three UF2 variants correspond to a TFT, an original encoder and a revision 2 encoder. Each half needs its own module build. The tested board's module revisions and the correct recovery images still need confirmation. Do not treat these builds as verified recovery files.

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

UF2 outputs are placed in the QMK source folder. The script checks required symbols, reports size and prints a checksum per artifact. Vial generates a random build ID, so checksums identify individual builds. Compare functional settings and symbols across rebuilds.

## Experimental per-key lighting

With the same environment, host GCC and rsync installed, run `bash firmware/build.sh sync`. The printed temporary directory holds isolated source copies, the host test and the three images under `vial/sync_*.uf2`. Keep the desired artifacts before temporary storage expires.

The [direct effect](https://github.com/vial-kb/vial-qmk/blob/dd43959ae5c08d8a28d38a1acf7b04e86b14a344/quantum/rgb_matrix/animations/vialrgb_direct_anim.h) waits for LED limit 68. QMK ends the left render range at 34. The script patches the copy to use QMK's split completion check. The USB controller also sends the other controller its own 34 HSV values in four acknowledged blocks. Only direct mode sends these packets, at most one every 8 ms. Unchanged blocks are skipped until reconnection or a two-second refresh.

The host test runs the patched effect and sync code with simulated QMK services. It covers both USB orientations, render completion, retries, unchanged colours, invalid input and recovery. Hardware timing, physical colours and module interaction still need testing. Both controllers need compatible transaction IDs. Keep Studio on whole-board preview until a matched pair and recovery images are verified.

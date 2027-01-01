# Context library

[Home](../README.md) · [Feature guide](features.md) · [Design brief](design.md) · [Engineering](engineering.md) · [Firmware](../firmware/README.md) · [Log](log.md)

Start here to pick up the project. Updated 2027-01-01. The log keeps the history. This page describes the present.

## Owner priorities

- Control individual key colours and customize the screen.
- Replace Vial with a fresh, calm, Apple-inspired experience on Windows.
- Preserve existing typing behaviour throughout.
- Avoid feature creep. Judge the priority of new ideas and record the low ones in the [feature guide](features.md#later-options).
- Commit each tested addition. Push only when the owner asks.

The owner does not use macros, combos, tap dance or key overrides, so editors for them are low priority.

## Current state

| Area | State |
| --- | --- |
| Keys and right encoder | Read, edit, save, verify and roll back. Confirmed on the keyboard, including restores from a Vial backup and a Studio project |
| Lighting | Any colour per key, separate backlight, Layer 1 colours, live preview and onboard saving. Confirmed after a power cycle |
| Display | Drag drawing in any colour, temporary send and startup drawing. Confirmed on the keyboard |
| Unlock and key test | Both work from Studio. All 58 keys detected |
| Interface | Four sidebar pages with one dark theme. Unsaved changes are listed in the sidebar and closing or opening a file asks about them |
| Packaging | Version 0.1.2. `installer/build.ps1` makes one setup file with a Start menu entry and uninstaller. Not code signed |

### Installed on the owner's keyboard

| Half | Module | Firmware |
| --- | --- | --- |
| Left, always USB | TFT display | art-v3 |
| Right | Encoder Rev 2 | Guarded profile encoder build |

Checksums, features and rollback notes are in [installed builds](../firmware/README.md#installed-builds).

### Where data lives

| Data | Location |
| --- | --- |
| Drafts | Studio's memory. Closing or opening a file asks before they are lost |
| Studio projects | `.halcyon` files on the PC, currently version 5 |
| Keys and encoder | The keyboard's Vial storage |
| Startup lighting and drawing | Separate flash sectors on the left controller |
| Live preview and sent drawings | Keyboard RAM. Lost at power off |
| Backups, firmware images and tools | `.tools`, private and ignored by Git |

The full key backup is `.tools/pre-art.vil`. It exists only on the owner's PC, so a second copy elsewhere is advisable.

## Known gaps and next steps

1. Use only Studio for a normal work week.
2. Unplug during a real save, and rehearse recovery to the vendor firmware and back.

After that, the [firmware publishing and update steps](features.md#firmware-publishing-and-updates) are next in line.

Not yet verified on hardware:

- A real power cut during a save. Interrupted writes are covered by simulation.
- Saving keys on the original vendor firmware. Simulated only.
- Recovery to the vendor firmware. The [recovery guide](recovery.md) lists the steps.
- The packaged app running on another PC. Smart App Control blocked it in Windows Sandbox.

Blood skips scrolled-out controls when tabbing and has no call to bring them into view. Keep every page within the opening window size.

## Decisions

| Decision | Reason |
| --- | --- |
| Blood 0.0.28 for the desktop app, C for device access and firmware | The native UI, device access and performance have held up so far. C# and WPF remain a fallback until packaging and accessibility checks pass |
| Extend splitkb's Vial-compatible firmware | Existing keys and Vial backups keep working |
| Keep USB on the left | The left controller stores startup lighting and the drawing |
| Pin the display build ID to `0x008259AD` | Vial clears stored keys when a build ID changes. The two updates since the pin kept every binding |
| Store colours as HSV within the firmware's 128 brightness limit | Any colour can be shown, and previews match the firmware's own conversion |
| Send finished lighting frames to the keyboard | The firmware does not need to know about Studio's switches or inheritance |
| Keep Send and Save separate for drawings | A quick look needs no unlock or flash write |
| Ask before every keyboard save and read it back | A failed save must never look like success |
| Wrap the window procedure in C to catch closing | Blood 0.0.28 has no close hook. The guard holds a copy of the project, so saving never waits on the app loop |
| Open at 1140 by 640 and keep every page within it | It fits the owner's 1440p screen at 200% scaling, and Tab cannot reach controls that are scrolled away |
| Ship one setup file written in C | The 0.1.0 zip held two install files and the owner opened the wrong one. Setup needs no extraction, administrator rights or extra runtime |
| Keep the console in the development build only | The command line checks need it. The package is built without one |
| MIT for the app, GPL version 3 or later for `firmware` | The app is original work. The firmware extends GPL code |
| Refuse colours that older firmware cannot store | Studio does not silently approximate a design |

## Hardware facts

| Subject | Evidence |
| --- | --- |
| Board | splitkb Halcyon Lily58 rev2, target `splitkb/halcyon/lily58/rev2` |
| Windows HID | VID/PID `8D1D:EA1D`, usage page/usage `FF60:0061`, 33-byte reports including the report ID |
| Firmware interface | Vial 6, eight layers, VialRGB 1, brightness limit 128 |
| LEDs | 68 in total: 58 keys and 10 underneath |
| Matrix | 10 by 11 on Studio firmware. The original firmware used 12 by 6. Studio opens both |
| Display | 135 by 240 TFT on the left. Studio draws a 9 by 11 picture and the firmware adds the live layer digit |
| Encoder | Rev 2 on the right |
| Flash | The build addresses 2 MiB. The vendor lists 16 MB |

The exact firmware originally installed was never identified. The [vendor recovery pair](../firmware/README.md#vendor-recovery) is saved privately.

## Why per-key lighting needs custom firmware

On the original firmware the right side went dark in direct mode while typing still worked. The [direct effect](https://github.com/vial-kb/vial-qmk/blob/vial/quantum/rgb_matrix/animations/vialrgb_direct_anim.h) reads a local array, and upstream [split transactions](https://github.com/vial-kb/vial-qmk/blob/vial/quantum/split_common/transactions.c) do not send that array to the other half. The effect also waits for LED 68 on the left, where rendering ends at 34.

Studio sync firmware fixes both. Studio requires a fresh reply from both halves and a complete LED map before live preview.

## Primary references

| Question | Where to look |
| --- | --- |
| Hardware and modules | [Halcyon series](https://docs.splitkb.com/product-guides/halcyon-series) · [Lily58 specifications](https://splitkb.com/products/halcyon-lily58) |
| Firmware and branch selection | [splitkb compilation guide](https://docs.splitkb.com/product-guides/halcyon-series/resources/compiling-firmware-qmk) · [Userspace repository](https://github.com/splitkb/qmk_userspace) |
| Screen drawing hooks | [Module documentation](https://github.com/splitkb/qmk_userspace/blob/halcyon/docs/MODULES.md) · [Display examples](https://github.com/splitkb/qmk_userspace/tree/halcyon/examples/display) |
| LED effects and indicators | [QMK RGB Matrix](https://docs.qmk.fm/features/rgb_matrix) |
| Vial protocol | [Vial](https://github.com/vial-kb/vial-qmk/blob/vial/quantum/vial.c) · [VialRGB](https://github.com/vial-kb/vial-qmk/blob/vial/quantum/vialrgb.c) |

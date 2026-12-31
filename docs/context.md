# Context library

[Home](../README.md) · [Feature guide](features.md) · [Design brief](design.md) · [Log](log.md)

## Owner priorities

- Control individual key colours and customize the screen.
- Eventually replace Vial. Start with a fresh, calm, Apple-inspired experience on Windows. The Vial screenshot documents capabilities and physical layout only.
- Preserve existing typing behaviour through migration.

## Evidence and unknowns

| Subject | Evidence | Still to verify |
| --- | --- | --- |
| Board | Vial screenshot identifies splitkb.com Halcyon Lily58 rev2. splitkb lists target `splitkb/halcyon/lily58/rev2`. | USB on left confirmed. Vendor recovery pair saved. Exact installed build and physical rollback unverified |
| Windows HID | Connected board identified as Halcyon Lily58 rev2, VID/PID `8D1D:EA1D`, usage page/usage `FF60:0061`. Windows reports 33 bytes each for input and output including the report ID. | Other hardware variants and physical reconnect behaviour |
| Layout | Screenshot shows layers 0–7, MO(1) and MO(2), right-side volume rotation and media play on press. | Private Vial export includes layers, encoder actions and advanced settings. Verify restore. Check physical positions against the device. |
| Display | Owner confirmed left display. Vendor firmware targets TFT LCD. | Orientation, resolution and hardware test. |
| Encoder | Owner confirmed right Rev 2 encoder (HLC_ENCODER_REV2). | Verify rotation and press after any firmware change. |
| Lighting | Live Vial 6 query returned 8 layers and VialRGB 1 with brightness limit 128. LED metadata identified 58 key lights and 10 underglow LEDs. | Physical order, active effects, synchronization and persistence |
| Desktop | Current environment is Windows. | Minimum Windows version, packaging and HID library |

## Current decisions

[Halcyon Studio](https://github.com/DeanMW/Halcyon-Studio) targets Windows first. Evaluate Blood 0.0.28 with native ui and ui.app on Windows x64. Keep C for QMK extensions. C# and WPF remain a fallback if Blood misses the feasibility gates. Maintain one desktop implementation. See the [engineering and test plan](engineering.md) for the first working slice, performance targets and release checks. Keep implementation small and reuse verified firmware features.

**Check stock capabilities first.** Upstream [Vial](https://github.com/vial-kb/vial-qmk/blob/vial/quantum/vial.c) reports VialRGB support. [Direct per-LED control](https://github.com/vial-kb/vial-qmk/blob/vial/quantum/vialrgb.c) has a separate compile-time guard. Verify direct mode, LED mapping, split behaviour and persistence independently on this build. The Vial GUI does not establish protocol limits. A firmware drawing example also does not establish USB image upload support.

## Implementation direction

- **Firmware** owns typing, onboard effects, display drawing and saved settings. Start from splitkb’s Vial-compatible branch for migration. Pin the tested source revisions and build options.
- **Device connection** translates capabilities and versioned commands into app operations. Check existing Vial commands first. Prototype a compatible extension for missing operations and test for conflicts before committing to a transport.
- **Target behaviour** · Studio edits a local draft. Preview is temporary. Save to keyboard writes supported settings and verifies them. Store large originals and PC-only preferences in the local profile.
- **Optional PC features** such as application switching and system statistics come later. Define what the display shows when disconnected. Measure transfer speed and storage before promising live animation or image uploads.

## Primary references

| Question | Where to look |
| --- | --- |
| Hardware and modules | [Halcyon series](https://docs.splitkb.com/product-guides/halcyon-series) · [Lily58 specifications](https://splitkb.com/products/halcyon-lily58) |
| Firmware and branch selection | [splitkb compilation guide](https://docs.splitkb.com/product-guides/halcyon-series/resources/compiling-firmware-qmk) · [Userspace repository](https://github.com/splitkb/qmk_userspace) |
| Screen drawing hooks | [Module documentation](https://github.com/splitkb/qmk_userspace/blob/halcyon/docs/MODULES.md) · [Display examples](https://github.com/splitkb/qmk_userspace/tree/halcyon/examples/display) |
| LED effects and indicators | [QMK RGB Matrix](https://docs.qmk.fm/features/rgb_matrix) |

These are starting points from the feasibility review. Record exact commits and test results in the log as work proceeds.

## Split lighting limitation

The owner observed that the right side went dark upon entering direct mode while typing still worked. Swatches did not visibly change the left side. The [VialRGB direct effect](https://github.com/vial-kb/vial-qmk/blob/vial/quantum/rgb_matrix/animations/vialrgb_direct_anim.h) reads a local array. Upstream [split transactions](https://github.com/vial-kb/vial-qmk/blob/vial/quantum/split_common/transactions.c) synchronize RGB Matrix configuration and suspend state. No transfer of the direct effect array is evident in that path. The installed firmware revision has not been matched to source. The pinned direct effect also waits for LED limit 68 on the left where rendering ends at 34. Both issues are addressed in the [experimental build](../firmware/README.md).

Use VialRGB solid mode 2 for whole-board swatch previews. Experimental live per-key output requires a fresh paired Studio sync v1 reply and a complete LED map. The owner reported successful paired per-key operation. Exhaustive mapping, underglow controls and restoration still need individual checks. Mode readback alone is insufficient.

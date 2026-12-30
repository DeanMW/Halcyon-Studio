# Context library

[Home](../README.md) · [Feature guide](features.md) · [Design brief](design.md) · [Log](log.md)

## Owner priorities

- Control individual key colours and customize the screen.
- Eventually replace Vial. Start with a fresh, calm, Apple-inspired experience on Windows. The Vial screenshot documents capabilities and physical layout only.
- Preserve existing typing behaviour through migration.

## Evidence and unknowns

| Subject | Evidence | Still to verify |
| --- | --- | --- |
| Board | Vial screenshot identifies splitkb.com Halcyon Lily58 rev2. splitkb lists target `splitkb/halcyon/lily58/rev2`. | Controller, wired setup, USB side, firmware version and matching recovery build |
| Windows HID | Connected board identified as Halcyon Lily58 rev2, VID/PID `8D1D:EA1D`, usage page/usage `FF60:0061`. Windows reports 33 bytes each for input and output including the report ID. | Firmware protocol, capabilities, other hardware variants and physical reconnect behaviour |
| Layout | Screenshot shows layers 0–7, MO(1) and MO(2), right-side volume rotation and media play on press. | Export all layers, encoder actions and advanced settings. Check physical positions against the device. |
| Display | Owner reports a screen. splitkb provides TFT examples. | Module type, side, resolution, orientation and revision. Left TFT is a hypothesis. |
| Encoder | Right encoder appears in Vial. | Physical side and revision. splitkb lists HLC_ENCODER and HLC_ENCODER_REV2. |
| Lighting | Vendor specifies individual key LEDs and underglow. QMK supports RGB Matrix. | Actual firmware flags, LED index order, brightness limits and synchronization between halves |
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

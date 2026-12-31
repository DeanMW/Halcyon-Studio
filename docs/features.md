# Step-by-step feature guide

[Home](../README.md) · [Context](context.md) · [Design](design.md) · [Log](log.md)

Use the [engineering and test plan](engineering.md) at each step.

## Progress toward replacing Vial

Estimate as of 2026-12-31 is **about 50% complete**. Five working capabilities and five remaining milestones give a rough scope estimate. The milestones vary in effort. The numbered sections below track overlapping engineering and verification work.

The following capabilities work with the owner's keyboard.

- Windows detection, capability checks and live binding comparisons
- Firmware on both controllers with split RGB synchronization and recovery images
- Private profile files, offline binding edits and verified migration between Vial layout shapes
- Live previews of any per-key and backlight colour, layer selection and separate brightness
- Onboard lighting with USB on the left, verified after a power cycle with automatic Layer 1 colours

| Remaining milestone | Completion check |
| --- | --- |
| 1. Display | Send artwork and layer labels to the left TFT and verify rotation, refresh and offline behaviour |
| 2. Key and encoder programming | Write changes safely from Studio, read back and restore a backup without Vial |
| 3. Advanced controls | Cover relied-on settings, unlock and diagnostics. The owner's backup uses no macros, combos, tap dance or overrides, so their editors are low priority |
| 4. Interface and performance | Sidebar pages, readable key names and the dark visual redesign are done. Finish unsaved-change status, keyboard use, scaling and contrast |
| 5. Release and recovery | Validate installation, rollback, disconnects and one week of Studio-only use |

Optional features below are excluded.

## 00 · Evaluate Blood on Windows

- [x] Compile a native UI and run native edit tests using the pinned toolchain.
- [x] Exercise multi-selection and layer switching via Windows UI Automation.
- [x] Verify 58 distinct sample positions and a local lighting profile round trip.
- [ ] Check keyboard navigation, scaling, contrast and a small image conversion.
- [ ] Measure cold startup, edit latency and idle memory over repeated runs. Test packaging on a clean Windows machine.
- [x] Identify the attached Lily58 rev2 configuration collection through read-only Windows HID metadata and repeat the scan.
- [x] Verify a non-mutating protocol query and physical unplug/reconnect. Keep configuration writes disabled.

**Decision** · Continue with Blood if the native UI, device access, distribution and performance checks pass with maintainable code. Record issues and try a focused fix before considering C# and WPF. Work on steps 01 and 02 can proceed during evaluation.

## 01 · Preserve the working keyboard

- [ ] Identify both modules, controller, USB side and current firmware. Photograph the layout.
- [x] Export the Vial layout. Inventory settings the export may omit, including lighting, macros and encoder bindings. Keep personal backups private.
- [x] Obtain matching stock firmware and document [bootloader entry and recovery](../firmware/README.md#vendor-recovery).

**Pass when** the backup reopens correctly, missing settings are recorded and the recovery files match the confirmed hardware. Resolve discrepancies before flashing.

## 02 · Prototype the experience

- [ ] Draw the actual staggered halves, thumb keys, inner keys and installed modules from a shared layout model.
- [ ] Build an offline prototype of the three tasks in the [design brief](design.md). Include disconnected, preview and unsaved states.
- [x] Complete the local profile round trip and automated editing tests in the engineering plan.

**Pass when** a first-time user can find a key, change its colour, undo and preview a screen without learning firmware terminology.

## 03 · Establish the firmware baseline

- [x] Before flashing, identify stock capabilities with read-only checks. Record VialRGB and direct mode separately. After backup, test reversible preview only if supported. Reuse working commands and list remaining gaps.
- [x] Pin splitkb sources and compile an unchanged Vial-compatible build for the verified modules.
- [ ] Archive reproducible baseline build metadata and checksums for both installed modules.
- [x] Install Studio sync v1 on both halves and verify restored bindings against the backup.
- [ ] Test every switch, layer, encoder direction, press, display and both lighting zones.
- [ ] Rehearse stock restoration and compare against step 01.

**Pass when** the custom build and restored stock build reproduce the recorded behaviour. Investigate any differences before adding features.

## 04 · Prove lighting and display control

- [ ] Illuminate one LED at a time at low brightness. Record physical key to LED mappings separately from underglow.
- [ ] Render a static palette and highlight navigation keys while holding a layer key.
- [x] Draw the built-in lily and live layer digit on the left TFT. The owner confirmed the digit changes from the right half.
- [x] Send custom artwork from Studio to the left TFT. The owner confirmed it on the keyboard with Studio closed.
- [x] Draw by dragging, with a 60-colour palette and sliders for any colour.
- [ ] Show any drawing colour on the left TFT. Built and simulated as art-v2. Needs a flash of the left half and a hardware trial.
- [ ] Verify physical rotation, sleep and wake, and that the lily returns after power loss.

**Pass when** all 58 positions match, releasing the layer restores the palette, and typing stays responsive while the screen updates.

## 05 · Connect Studio

- [x] Detect the correct board, read capabilities and show firmware compatibility. Keep unknown devices read-only.
- [ ] Prototype temporary colour and screen updates. Test reconnects, split synchronization and compatibility with existing Vial operations.
- [ ] Separate preview from persistent saves. Validate payloads, handle interrupted writes and read back saved state.

**Pass when** cancelling restores the previous state, unplugging during a save leaves a usable board, and a verified save survives power cycling.

## 06 · Ship the first usable customization tools

- [x] **Select all keys** in Lighting and live per-key preview. Put it beside Clear selection, support Ctrl+A in the lighting editor, select all 58 keys without changing underglow and let Undo reverse a bulk colour change in one step.
- [x] Lighting editor with multi-select, layer overrides, any colour, and separate switches and brightness for keys and backlight.
- [x] Save any colour onto the keyboard with the rgb-v1 firmware. The owner confirmed it, including after a power cycle.
- [ ] Display editor with a device-sized preview and supported text or layer widgets. Enable image transfer only after validating storage and upload support. Expose supported formats and size limits.
- [ ] Provide named profiles, duplicate, export, validated import and restore. Mark what lives on the PC.

**Pass when** the owner can save and switch two distinct designs without recompiling. Reopen Studio and verify the actual device state.

## 07 · Replace Vial’s configuration features

- [ ] Read and edit key actions, transparent and disabled positions, layer actions and encoder bindings. Preserve unfamiliar values unchanged.
- [ ] Inventory each remaining Vial tab below against the actual board. Implement in order of owner usage. Record unsupported features and agreed exclusions.
- [x] Save main-key changes from Studio with confirmation, readback and rollback. The owner confirmed a change and its undo on the keyboard.
- [x] Save right encoder turns and press from Studio. The owner confirmed it on the keyboard.
- [x] Assign any ordinary, media, mouse, layer or lighting key from a grouped picker, with modifier combinations.
- [x] Start a key draft directly from the keyboard and keep it in a Studio project.
- [ ] Restore keys on the keyboard from a saved Studio project. Simulated. Needs a hardware trial.
- [x] Unlock and relock the keyboard from Studio when saving lighting. The owner confirmed it on the keyboard.
- [x] Test every physical switch and the encoder press in Studio. The owner found no issues.
- [ ] Import a copy of the original backup, show a difference preview and verify a round trip. Block writes that would silently discard settings.

| Screenshot feature | Studio destination | Verification |
| --- | --- | --- |
| Keymap, Layout | Keys | Compare all eight layers and physical options |
| Lighting | Lighting | Verify existing effects and new overrides |
| Macros, Tap Dance, Combos | Actions | Test sequences, timing and chords |
| Key Overrides, Alt Repeat Key | Actions | Test modifier and repeat behaviour |
| QMK Settings | Keyboard settings | Compare supported values after reconnect |
| Matrix tester | Diagnostics | Check each physical switch |

**Pass when** every relied-on workflow works with Vial closed, including any required device unlock, diagnostics and backup recovery.

## 08 · Retire Vial

- [ ] Package the Windows app, test installation on a system without Vial and document updates and recovery.
- [ ] Use Studio alone for a normal work week. Log gaps, resolve them and repeat failed tests.
- [ ] Decide whether retaining the Vial protocol helps compatibility. Evaluate a QMK-only build separately if needed.

**Pass when** the [completion criteria](../README.md) hold and the stock rollback path remains available.

## Later options

- [ ] **Save TFT artwork in Studio profiles** (low priority). Drawings are currently lost when Studio closes. Deferred on 2026-12-31 because they are quick to redraw and key programming matters more for replacing Vial. Revisit once milestone 2 is complete.

Application profiles, system metrics, media metadata and animations depend on measured hardware limits and user interest. Keep them outside the replacement milestone.

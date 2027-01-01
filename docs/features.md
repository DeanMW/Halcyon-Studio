# Step-by-step feature guide

[Home](../README.md) · [Context](context.md) · [Design](design.md) · [Log](log.md)

Use the [engineering and test plan](engineering.md) at each step.

## Progress toward replacing Vial

As of 2027-01-01 the main editing features work on the owner's keyboard. What remains is packaging, recovery and proving Studio in daily use. The numbered sections below track overlapping engineering and verification work.

The following capabilities work with the owner's keyboard.

- Windows detection, capability checks and live comparison of keys and encoder actions
- Key and right encoder editing with a grouped picker, confirmation, readback and rollback
- Key drafts read straight from the keyboard, and restore from a Vial backup
- Any colour per key, separate backlight controls, Layer 1 colours and live preview
- Onboard lighting that survives a power cycle, saved with an unlock inside Studio
- Drag drawing in any colour on the left screen, kept as the startup picture
- A key test covering all 58 keys and the encoder press
- Studio projects holding lighting, the drawing and keys
- Unsaved changes listed in the sidebar, with a question before closing or opening a file
- A visible keyboard focus outline, readable contrast, and pages that fit a 1140 by 640 window
- Firmware updates that keep key bindings, with checksummed images and saved vendor recovery files

| Milestone | Status | Still to do |
| --- | --- | --- |
| 1. Display | Working | Nothing required. Sleep and wake confirmed |
| 2. Key and encoder programming | Done | Nothing. Restoring keys from a Studio project is confirmed |
| 3. Advanced controls | Done | Nothing. The owner's backup uses no macros, combos, tap dance, overrides or tap-hold keys, and its settings show no customization that needs an editor |
| 4. Interface and performance | Nearly done | Try a full keyboard-only task. 200% scaling, focus outline, contrast and window size are done |
| 5. Release and recovery | In progress | Validate rollback, disconnects and one week of Studio-only use. Packaging is done |

Optional features below are excluded.

### Order of remaining work

1. Use only Studio for a normal work week, and fix what gets in the way.
2. Unplug the keyboard during a real save, and rehearse recovery to the vendor firmware and back.
3. Consider the [later options](#later-options).

## 00 · Evaluate Blood on Windows

- [x] Compile a native UI and run native edit tests using the pinned toolchain.
- [x] Exercise multi-selection and layer switching via Windows UI Automation.
- [x] Verify 58 distinct sample positions and a local lighting profile round trip.
- [x] Check text contrast, Tab order and visible focus. The results and fixes are in the log.
- [x] Check real 200% scaling. The owner confirmed the whole window fits.
- [ ] Check a full keyboard-only task.
- [ ] Measure cold startup, edit latency and idle memory over repeated runs. Single runs are in the log. Test packaging on a clean Windows machine.
- [x] Identify the attached Lily58 rev2 configuration collection through read-only Windows HID metadata and repeat the scan.
- [x] Verify a non-mutating protocol query and physical unplug/reconnect. Keep configuration writes disabled.

**Decision** · Continue with Blood if the native UI, device access, distribution and performance checks pass with maintainable code. Record issues and try a focused fix before considering C# and WPF. Work on steps 01 and 02 can proceed during evaluation.

## 01 · Preserve the working keyboard

- [ ] Identify both modules, controller, USB side and current firmware. Photograph the layout.
- [x] Export the Vial layout. Inventory settings the export may omit, including lighting, macros and encoder bindings. Keep personal backups private.
- [x] Obtain matching stock firmware and document [bootloader entry and recovery](../firmware/README.md#vendor-recovery).

**Pass when** the backup reopens correctly, missing settings are recorded and the recovery files match the confirmed hardware. Resolve discrepancies before flashing.

## 02 · Prototype the experience

- [x] Draw the actual staggered halves, thumb keys and encoder from a shared layout model.
- [x] Build an offline prototype of the three tasks in the [design brief](design.md). Include disconnected, preview and unsaved states.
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

- [x] Map every key to its LED, separately from underglow, using the map reported by the firmware.
- [x] Show a saved base palette and different Layer 1 colours while holding its layer key. The owner confirmed both.
- [x] Draw the built-in lily and live layer digit on the left TFT. The owner confirmed the digit changes from the right half.
- [x] Send custom artwork from Studio to the left TFT. The owner confirmed it on the keyboard with Studio closed.
- [x] Draw by dragging, with a 60-colour palette and sliders for any colour.
- [x] Keep a drawing on the keyboard after power loss with the art-v3 firmware. The owner confirmed it on the keyboard.
- [x] Show any drawing colour on the left TFT with the art-v2 firmware. The owner confirmed it on the keyboard.
- [x] Redraw after sleep and wake. The owner confirmed the drawing, layer digit and lights return.

**Pass when** all 58 positions match, releasing the layer restores the palette, and typing stays responsive while the screen updates.

## 05 · Connect Studio

- [x] Detect the correct board, read capabilities and show firmware compatibility. Keep unknown devices read-only.
- [x] Show temporary colours and drawings on the keyboard, separately from permanent saves.
- [x] Validate, confirm and read back every permanent save. Interrupted writes are covered by simulation.
- [ ] Test repeated reconnects and unplugging during a real save.

**Pass when** cancelling restores the previous state, unplugging during a save leaves a usable board, and a verified save survives power cycling.

## 06 · Ship the first usable customization tools

- [x] **Select all** in Lighting, with Ctrl+A. It selects all 58 keys, leaves the backlight alone and undoes a bulk colour change in one step.
- [x] Lighting editor with multi-select, layer overrides, any colour, and separate switches and brightness for keys and backlight.
- [x] Save any colour onto the keyboard with the rgb-v1 firmware. The owner confirmed it, including after a power cycle.
- [x] Display editor with a device-sized preview, drag drawing and a live layer digit.
- [x] Save and open named projects holding lighting, the drawing and keys, with validated import.
- [x] Warn before closing or opening a file with unsaved changes, and show unsaved status on every page.

**Pass when** the owner can save and switch two distinct designs without recompiling. Reopen Studio and verify the actual device state.

## 07 · Replace Vial’s configuration features

- [x] Read and edit key actions, transparent and disabled positions, layer actions and encoder bindings. Unfamiliar values are kept unchanged.
- [x] Inventory each remaining Vial tab below against the owner's backup. Actions and keyboard settings are unused, so their editors are excluded from the replacement milestone.
- [x] Save main-key changes from Studio with confirmation, readback and rollback. The owner confirmed a change and its undo on the keyboard.
- [x] Save right encoder turns and press from Studio. The owner confirmed it on the keyboard.
- [x] Assign any ordinary, media, mouse, layer or lighting key from a grouped picker, with modifier combinations.
- [x] Start a key draft directly from the keyboard and keep it in a Studio project.
- [x] Restore keys on the keyboard from a saved Studio project. The owner confirmed it.
- [x] Unlock and relock the keyboard from Studio when saving lighting or a drawing, or testing keys. The owner confirmed it on the keyboard.
- [x] Test every physical switch and the encoder press in Studio. The owner found no issues.
- [x] Import a Vial backup, review the differences and restore its keys and encoder actions. The owner confirmed it after the rgb-v1 update. Macros and settings are never written.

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

- [x] Package the Windows app with an installer, updates, an uninstaller and a [recovery guide](recovery.md).
- [ ] Run the packaged app on a second PC. Windows Sandbox installed it, then Smart App Control blocked it because it is not signed.
- [ ] Use Studio alone for a normal work week. Log gaps, resolve them and repeat failed tests.
- [ ] Decide whether retaining the Vial protocol helps compatibility. Evaluate a QMK-only build separately if needed.

**Pass when** all [milestones](#progress-toward-replacing-vial) are complete and the stock rollback path remains available.

## Firmware publishing and updates

A feasibility check found that Studio can do this. These steps mostly help other people, so they come after the week of Studio-only use. None is part of replacing Vial.

| Step | Priority | Work |
| --- | --- | --- |
| 1. Publish firmware files | Next of these. The repository is public | Finish the [publishing checks](../firmware/README.md#licence-and-publishing-images) and add manual instructions to the release |
| 2. **Update firmware** for the left half | Medium, after the Studio-only week | Flash an image included with Studio, then check pairing, keys and lighting |
| 3. **Check for updates** | Medium, after step 2 | Look at GitHub releases only when asked. Needs a public repository and a version number in the firmware |
| 4. First-time setup and the right half | Low | Guide people from the vendor firmware, keep their keys, and support other modules. Needs testers with other keyboards |

Rules for the flasher:

- Identify the half and its display before entering the bootloader. Both halves look the same once there.
- Back up keys first. Refuse an image with the wrong checksum or for another module.
- Continue only when exactly one `RPI-RP2` drive appears.
- The unlocked firmware accepts a bootloader command, so the left half should not need its reset button. This is read from the source and not yet tried on the keyboard.
- The bootloader is in read-only memory, so a failed copy can be repeated. Holding Boot while connecting USB always reaches it.

## Later options

- [x] **Save TFT artwork in Studio profiles.** Raised from low priority once drawings became full colour.

| Idea | Priority |
| --- | --- |
| Editors for macros, combos, tap dance and key overrides | Low. The owner does not use them |
| Keys that act differently when tapped and held | Low. None are in use. Existing ones are kept |
| Vial keyboard settings page | Low. No customized settings were found in the owner's backup |
| Key search, drag to select keys, light and high contrast themes | Low |
| Code signing | Low. Needs a paid certificate or service. Only matters for PCs with Smart App Control on, or for sharing Studio |
| Lighting effects such as breathing or rainbow | Low |
| Importing photos or adding text to the display | Low. Drawing covers the current need |

Application profiles, system metrics, media metadata and animations depend on measured hardware limits and user interest. Keep them outside the replacement milestone.

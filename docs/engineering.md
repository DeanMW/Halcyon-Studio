# Engineering and verification

[Context](context.md) · [Roadmap](features.md) · [Evidence log](log.md)

## Build and toolchain

Use [Blood 0.0.28](https://github.com/anomalyco/blood/releases/tag/v0.0.28) on Windows x64. [Windows support](https://github.com/anomalyco/blood/blob/v0.0.28/docs/windows-bootstrap.md) is experimental. Keep the compiler version and studio/package.lock together. Check upstream changes before upgrading. Keep C for splitkb QMK firmware.

Use one desktop package with co-located tests. Keep edit logic independent of UI and hardware. Reuse Blood UI, prefer standard packages, and justify new dependencies. Avoid a background service, database, plugin system or a second app.

### Reproduce locally

Install Visual Studio C++ Build Tools and Windows SDK. Extract the official Windows x86_64 Blood ZIP into .tools with bin and share side by side. Verify the archive against the published SHA256SUMS.txt. Use LLVM 20.1.8 on PATH or in .tools/llvm. From the repository root in PowerShell run the following. First use may fetch locked packages.

~~~powershell
$env:Path = "$PWD\.tools\bin;$PWD\.tools\llvm\bin;$env:Path"
Set-Location studio
blood version
blood check
blood test
blood build
.\studio.exe
~~~

For a live integration test, attach exactly one matching Lily58 rev2. In a separate PowerShell session with the same PATH inside studio, set `$env:STUDIO_TEST_LILY58="1"` and `$env:BLOOD_NO_VERDICT_CACHE="1"`, then run `blood test --tag hardware`. Without the opt-in the hardware test does no work. Use `blood test --skip-tag hardware` for offline CI.

After building, run `.\tests\ui.ps1` from the repository root to drive every page. Add `-Keyboard` to include read-only checks with one attached Lily58, and `-Screenshots <folder>` to save images. The keyboard checks expect the right encoder to use its default volume action. The window test never confirms a keyboard write. It saves one project in the temporary folder to check closing, then deletes it. It also fails if a button falls outside the window or a picker label is cut short. Leave the mouse still while it runs, because real movement over the window spoils the simulated drags.

### Simulations

Run these in WSL. They connect Studio's Windows device code to the firmware handlers in memory, so no keyboard is needed.

| Script | Covers |
| --- | --- |
| `tests/keys.sh` | Saving, verifying and rolling back keys and encoder actions |
| `tests/onboard.sh` | Saving lighting on current and older firmware |
| `tests/preview.sh` | Live preview and restoring the previous lighting |
| `tests/art.sh` | Sending and saving drawings |
| `tests/unlock.sh` | Unlocking, relocking and the key test |

`firmware/build.sh` runs the firmware host tests before it compiles. See the [firmware guide](../firmware/README.md).

### Performance

Run `.\studio\measure.ps1` after building. Use `-IdleSeconds` and `-Runs` to change its length. The last recorded run, on the focus outline build, measured 17.01 ms selection p95, 110 MiB working set and no idle CPU over five seconds. The target is p95 under 50 ms. This was one short run, not the 60-second check below.


Stop on a failed command. Use the same check, native test and build steps for future Windows CI. Keep device access out of unattended runs. The compiler-generated package instructions apply inside studio. The executable and local tools are ignored by Git.

## Where things are

| Files in `studio` | Purpose |
| --- | --- |
| `main.blood` | State, messages, sidebar and pages |
| `theme.blood`, `colour.blood` | Shared controls, colours and conversion |
| `layout.blood`, `remap.blood`, `names.blood` | Reading layouts, changing bindings and key names |
| `editor.blood`, `picker.blood`, `keywrite.blood` | Key editing, the key picker and saving keys |
| `snapshot.blood`, `snapshot_view.blood` | Reading the keyboard and comparing it |
| `preview.blood`, `onboard.blood`, `leds.blood` | Live preview, saving lighting and the LED map |
| `artwork.blood`, `display.blood` | Drawing and the display page |
| `profile.blood`, `drafts.blood` | Project files and unsaved changes |
| `keytest.blood`, `discovery.blood` | Key test and device detection |
| `discovery.c` | All keyboard communication |
| `dialog.c` | File dialogs, the window icon and the question before closing or opening |

| Files in `installer` | Purpose |
| --- | --- |
| `build.ps1` | Builds a windowed copy of Studio, adds the icon, and packs everything into one setup file in `dist` |
| `setup.c`, `setup.rc`, `setup.manifest` | The setup program and the files it carries. `/quiet` asks nothing and `/name "Other name"` installs a separate test copy |
| `uninstall.ps1` | Removes the installed files, shortcut and Windows entry |
| `icon.py`, `studio.ico` | The icon, drawn from the built-in lily |

The package version comes from `studio/package.blood`. Raise it for each release, then tag the commit `v` plus the version and attach the setup file from `dist` to a GitHub release. Scan it for personal paths first.

## First working slice

This was the original plan and is complete. The model has since grown: projects are version 5 and store any colour, separate backlight settings, the drawing and keys.

1. Load a clearly marked sample board. Give each physical key a stable ID. Keep geometry, matrix coordinates and LED indices distinct. Never derive wire order from screen position.
2. Select two keys, edit a colour on one layer, undo the gesture and reset an override to inherit the base. Show the effective colour on both halves. Use the same model for rendering, hit testing and edits.
3. Save and reopen a **local** versioned JSON profile. Include the board and layout revision, base palette and a layer array with zero for inheritance and 1–4 for explicit swatches. Preserve unknown data or reject incompatible edits. Validate sizes, IDs and ranges before replacing a file. Keep the last good copy.
4. Read capabilities from a connected board through a narrow device interface with simulated responses in tests. Unknown devices receive no commands. Recognized but unsupported firmware stays read-only. Respect device locks. Never log macros or typed input.

## Device and performance rules

- Keep the last verified snapshot separate from the editable draft. Compare against a fresh read before overwriting external edits. Cancel discards temporary output. Reapply the snapshot when supported. On disconnect retain the draft and require a new comparison before writing.
- Use one serialized, cancellable device session off the UI thread. Bound timeouts and retries. Drop stale replies after reconnect. Combine drag updates into the latest pending preview. Never drop a save or retry an uncertain write without checking device state.
- Preview only through a proven volatile command. Otherwise preview locally. Save changed values explicitly, read back and compare normalized values. Report partial or unverifiable results honestly. Require a power-cycle test before describing a feature as persistent.
- Redraw changed keys or display regions. Avoid idle animation, repeated discovery loops and per-frame file writes. Keep keyboard scanning independent of screen transfers. Reuse firmware buffers and measure available flash, RAM and persistent storage before adding assets.
- Measure Release builds on a recorded PC and board. Initial targets are p95 under 50 ms from input to visible local change over 100 edits and under 100 ms to visible LED change where supported. Separate device timing from UI timing. Check 60 seconds idle for unnecessary activity and repeated connect/edit/disconnect cycles for growing memory or handles. Compare typing and scan behaviour with stock under load. Profile before optimizing.

## Test gates

Add tests with the behaviour they cover. A bug fix starts with a failing regression case where reproducible.

| When | Checks | Pass condition |
| --- | --- | --- |
| Every desktop change | Unit tests for geometry, 58 stable keys, valid matrix and LED maps, layer precedence, transparent vs disabled actions, undo, colour conversion and profile round trips | No collisions or silent data loss. Include boundary inputs and independent expected results |
| Device code changes | Replay sanitized request and response fixtures through the real codec with simulated I/O. Exercise truncated, oversized, stale and unknown reports, lock state, busy device, timeout, cancellation, disconnect, partial save and readback mismatch | Invalid input fails safely. No accidental writes, false success, stale edits or unbounded queue |
| Import or rendering changes | Malformed files, future schemas, oversized images, wrong board, unknown keycodes, crop and rotation reference cases | Original profile survives errors. Valid data survives export and reimport |
| UI changes | Automate the main offline edit, undo and reopen path through Windows UI Automation once stable. Manually run the [design tasks](design.md) with keyboard, Narrator, high contrast, 100% and 200% scaling | Focus, labels, contrast and draft recovery work without colour or mouse dependence |
| Firmware changes | Compile exact module combination. Run relevant [QMK host tests](https://docs.qmk.fm/unit_testing) for custom logic where supported by the pinned fork. Check packet bounds, brightness clamps, split mapping and storage limits | Builds fit measured budgets. Document any missing host coverage and test on hardware |
| Device milestone or release | Test both halves, all keys and layers, encoder, underglow, screen, sleep/resume, reconnect, failed save, power cycle, stock recovery and operation with Studio closed | Compare against baseline. No missed or stuck keys in a repeatable sequence during rapid previews. Verify persistence and rollback |
| Release | Clean Windows install without Vial, upgrade preserving profiles, uninstall, offline launch and performance checks above | Record tested OS, build, timing samples, failures and recovery in the log |

For documentation changes check local links, roadmap references and `git diff --check`. Record blocked and unrun tests separately from passes.

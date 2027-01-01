# Project log

[Home](../README.md) · [Context](context.md) · [Feature guide](features.md)

## 2026-12-30 · Phase 0 started

The owner selected a Blood trial. This supersedes the earlier C# default. Local Blood 0.0.28 (#905363dd), Clang 20.1.8, MSVC 14.51.36231 and Windows SDK 10.0.26100.0 built a 1,468,928-byte offline executable. Blood ZIP SHA-256 was 096ab95093b94792736121437f43f5eed7a240d14030196c126db79dd1f6aa0b.

Source check, build and three native tests passed. The visible window exposed 98 automation descendants. Invoking Esc, Enter, Ocean and Base layer showed two selected keys and Layer 1. Hidden mode did not expose a window. Working set was roughly 180–183 MiB after three seconds in two visible runs. This is a startup observation, not an idle benchmark.

The app has four swatches, two layers and one-step undo. No hardware commands, persistent files from editing or firmware changes. Windows reported generic keyboards without a confirmed Lily58 identity. Next verify geometry, file round trips, performance and read-only HID as outlined in phase 0.

## 2026-12-30 · Engineering review

Repository renamed to Halcyon Studio. Adopt C# with WPF on .NET 10 LTS for Windows and C for firmware. Check stock VialRGB before extending the protocol. These implementation defaults supersede the initial planning note below.

Only .NET SDK 8.0.423 was visible. QMK and the ARM compiler were absent from the current PowerShell PATH. Provision the .NET 10 SDK before desktop builds and verify the vendor build environment before firmware work. No implementation exists yet. Hardware and performance tests remain pending.

## 2026-12-30 · Planning

**Owner decisions** · Replace the Vial app eventually. Prioritize individual key lighting and screen customization. Design a fresh Apple-inspired interface.

**Proposed approach** · Windows first, working name Studio, retain Vial compatibility during migration. No framework or transport selected.

**Current step** · 01. Hardware details, backup coverage and recovery files remain unverified. The offline prototype can proceed independently.

## How to maintain this library

After each tested change, add an entry below. Update the context when assumptions become facts and mark the corresponding guide step complete only after its test passes. Keep private macro contents and personal device identifiers out of shared notes.

### Entry template

- Date and guide step
- Decision and reason
- Hardware, source commit, build options and app version
- Test performed, expected behaviour and actual result
- Evidence or artifact location
- Recovery result for firmware changes
- Remaining questions and next action

## Phase 0 · Layout verification

The offline view uses an explicit column map, mirrored stagger, separate halves and taller Space and Enter keys. Four native tests passed without cached verdicts. Windows UI Automation found 58 named key controls at 58 distinct rectangles. Physical alignment, scaling and keyboard navigation remain to be checked.

## Phase 0 · Local lighting profile

Save and load one versioned JSON palette under LocalAppData. Blood provides atomic text replacement. The prototype uses 58 entries per layer in stable ID order. Validate size, version, board, layout, lengths and colour ranges before applying. Load supports one undo.

Eight uncached native tests passed and the Windows build succeeded. In an isolated LocalAppData folder, UI Automation saved Rose on Esc and Iris on Layer 1, changed the override, reloaded and verified both values. An invalid file left the palette intact. Named profiles and device storage remain future work.

## Phase 0 · Release measurement

Build with `blood build --release` in studio, then run `.\measure.ps1` there without interacting. The script observes the window handle, waits two seconds, samples untouched idle for 60 seconds, toggles Esc 100 times via Windows UI Automation and samples CPU again. The selection metric measures accessibility feedback including automation overhead. Actual frame presentation and cold boot remain unmeasured.

Baseline 8d0d6f8 showed 822 ms to the window, 182.53 MiB working set (+1.18 MiB, +15 handles), 0 ms idle CPU and 9.47 ms p95 selection. Reusing eight frame-local styles replaces 62 key and palette style calls. Two short candidate runs (3 seconds idle) showed 756/729 ms to window, 181.33/181.38 MiB and 8.11/8.65 ms p95. These runs do not establish a memory improvement. Eight uncached tests passed.

Open issue on both builds — after UI Automation, Studio consumed about 1.9–2.0 CPU seconds in two wall seconds. Compare ordinary input and accessibility activity before attributing the cause.

## Phase 0 · Offline display

Rendered a 9 by 16 indexed sample at 15x scale with a dynamic layer digit and RGB565 quantization. Portrait and landscape reflect the published display dimensions. The installed module, physical orientation and actual firmware pixel format remain unknown. Ten uncached native tests passed. Windows UI Automation verified both preview sizes, layer switching and selection retention on return to Lighting.

## Phase 0 · Post-input CPU investigation

Release fa55f6b reproduced the spike without an accessibility client. Two seconds after launch, send a mouse move, left button down and up to Studio at client position (45, 208) at 100% scaling. This selected Esc. Before any accessibility query, observed 1.91 CPU seconds over two seconds. A separate 15-second run sampled 1.97, 1.97, 1.94, 1.73 and 1.92 CPU seconds in five two-second windows separated by one second. A thread created around the click accumulated 14.47 CPU seconds. Cause remains unconfirmed.

Discarded two Runner.next experiments. WindowHost.wait(8) did not reduce CPU. Sleeping 4 ms after sub-millisecond turns raised selection p95 to 19.26 ms without reducing CPU. Restored ui.app.run and reran check, ten uncached tests and release build successfully. Treat sustained CPU after interaction as an open feasibility issue. Next isolate rendering and host behaviour in a minimal window using a sampling profiler.

## Phase 0 · Read-only Windows discovery

Windows identified the attached Halcyon Lily58 rev2. The native bridge requests zero access, filters paths case-insensitively and confirms VID/PID, HID usage and both report lengths. Startup and manual refresh take a snapshot. No input capture, persistent handle, background polling or HID commands. Windows reported one matching interface across 100 scans in 46 ms with 70 process handles before and after the loop. The standalone probe compiled with Clang warnings treated as errors. Blood check, 12 uncached tests with hardware opt-in and the release build passed. The visible refresh control and a physical reconnect have yet to be tested. The PC game can stay in focus during the descriptor tests.

## Phase 0 · Firmware inspection

The connected board returned Vial 6, eight layers, VialRGB 1, brightness limit 128 and 68 LEDs. The getter for LED count is guarded by direct mode in [VialRGB](https://github.com/vial-kb/vial-qmk/blob/vial/quantum/vialrgb.c). This indicates direct support. It does not verify physical LED order, split synchronization or persistence. The CLI uses the fixed getters from [Vial](https://github.com/vial-kb/vial-qmk/blob/vial/quantum/vial.c) and [VIA](https://github.com/vial-kb/vial-qmk/blob/vial/quantum/via.h). Each transfer has a 500 ms wait before cancellation. The native probe and release CLI agreed. Thirteen uncached tests passed.

## Phase 0 · Read-only LED map

The release CLI verified 58 distinct profile assignments and key indices 5–33 and 39–67. Indices 0–4 and 34–38 are underglow according to [QMK flags](https://docs.qmk.fm/features/rgb_matrix). Index 0 also reports row 10, column 0. Classify flags before decoding coordinates. The rev2 decoder rejects unknown flags, duplicated, missing or invalid key positions and truncated metadata. It expects mirrored right columns. Current keycodes and physical illumination remain unverified. Fifteen uncached tests, source check and release build passed.

## Phase 0 · Live keyboard preview

The opt-in preview uses a background Windows worker and one pinned HID handle. It validates the map, snapshots the existing VialRGB mode, sends volatile key HSV batches and verifies direct mode. The editor combines queued edits and skips unchanged LEDs. No 0x09 save is sent. Stop and normal close attempt restoration. Per-LED colour readback is unavailable.

Sixteen uncached tests passed. A native test confirmed direct mode and a one-key update. Windows UI Automation exercised selection, Rose, Layer 1, Ocean, undo, Stop and close. A competing inspector initially disrupted replies. The final build blocked the competing session and restored mode 28, speed 101, HSV 211/198/128 after both Stop and close. Actual LED appearance and split synchronization still need visual confirmation.

## Vial file inspection

The supplied 17,433-byte Vial v1 JSON export has eight layers of 12 rows by six columns. Module rows 5 and 11 are separate from the 58 main switches. Per layer, four positions are holes and ten are module slots. Vial 6 and VIA 9 are recorded alongside encoder bindings, layout options, 16 macro slots, 32 slots each for tap dance, combos, key overrides and alternate repeat, and 26 settings. The file has no Studio lighting palette.

The layout validator accepts this board shape, extracts 464 main switch labels across eight layers and retains the original UTF-8 document for lossless copying. It does not interpret macro actions or validate every Vial setting. The source remains private. Seventeen offline tests passed.

## Portable Studio profiles

Replaced the single fixed file with Windows Open and Save As. Studio v2 embeds the unmodified Vial text alongside the versioned lighting profile. Legacy JSON remains readable. Display labels are read-only. Files up to 6 MiB and embedded Vial documents up to 1 MiB are supported. Vial export requires a new filename.

Windows GUI testing used the supplied backup, a Unicode filename, layer navigation, Save As, reopening and Export Vial copy. The original and copy matched by SHA-256. The Studio file with the sample lighting edit was 20,603 bytes. All 19 offline tests and the release build passed.

## Offline binding editor

The Keys view edits one switch on the selected Vial layer. Common assignments and copying a binding across layers are supported. One-step binding undo is independent from palette undo. Edits replace an individual JSON token and revalidate the resulting layout. Module actions remain untouched. Replacing an MO binding requires confirmation. Full layer reachability analysis remains pending.

All 22 offline tests passed. Windows UI Automation changed Q to Backspace in a temporary draft, undid and repeated the edit, saved a Studio project, reopened it and exported a Vial copy. The output differed only at the expected token. The original hash and edited lighting palette were verified. No binding writes were sent to hardware.

## Read-only switch snapshot

The Vial 6 reader uses [VIA get-buffer](https://github.com/vial-kb/vial-qmk/blob/vial/quantum/via.c) with at most 28 data bytes per reply. It checks the echoed offset and length before accepting each range. This targets the observed eight-layer, 12 by 6 rev2 matrix. Five rows per half are read, skipping module rows. [Keycode names](https://github.com/vial-kb/vial-qmk/blob/vial/quantum/keycodes.h) are a subset with a numeric fallback. Comparison is by label. The release CLI found zero differences in 464 main bindings against the supplied Vial backup. This does not compare the encoder, macros, module actions, lighting or settings. All 23 offline tests passed.

## Snapshot comparison view

Read keyboard runs a single Windows worker, then displays a separate read-only view. No reads run during lighting preview. The editor keeps its own layer, selection and undo state. UI Automation verified a standalone read, layer navigation, a matching backup, one temporary Q to Backspace difference, a refresh, return to draft and undo back to zero differences. The original file hash was unchanged. No binding writes were issued.
Release build, source check and all 25 uncached tests with hardware opt-in passed. The release executable reported zero label differences.

## Split lighting correction

Retired live direct mode after the right-side blackout report. The temporary whole-board preview uses the supported solid effect and verifies HSV after every change. It keeps local key selections and edits separate. A native test read back mode 2 with all four distinct HSV triples. UI Automation selected all four swatches and confirmed the local selection was retained. Both Stop and close restored mode 28, speed 101, HSV 211/198/128. No save command was sent. All 25 uncached tests passed. The installed studio.exe matched the tested release binary by hash.

## Whole-board confirmation and baseline builds

The owner confirmed solid colour preview worked on both halves. This is the supported stock preview. Per-key colour output remains experimental.

Built the three upstream Vial variants in WSL using the [pinned baseline](../firmware/README.md). Plain make ignored the external keymap rules in this setup and emitted identical, invalid candidates. Only the QMK CLI outputs with verified VialRGB and module symbols are counted. TFT text size was 106960 bytes. Both encoder builds used 82516 bytes of text. No device was flashed. Physical modules, recovery images and board behaviour remain unverified.

## Split lighting experiment

The pinned Vial sources explain two likely causes of the failed direct preview. The left render range could never finish and the peer lacked per-LED colours. Added an [isolated firmware experiment](../firmware/README.md#per-key-lighting-sync) and host regression test. Both simulated USB orientations passed. All three builds passed ELF checks and contained the receiver. TFT text grew by 444 bytes to 107404 and each encoder by 452 bytes to 82968. No changes to the installed firmware or desktop preview. Before hardware trials, identify both modules and obtain matching recovery images.

## Wired recovery pair

Owner confirmed left USB and display plus right encoder Rev 2. Saved the [vendor recovery pair](../firmware/README.md#vendor-recovery) privately. Verified the Vial UID against the export, USB identifiers, RP2040 UF2 block layout and pinned hashes. Missing and corrupted test copies failed as expected. Rebuilt the sync experiment, passed simulation and compared both selected UF2 payloads to their ELF binaries byte for byte before saving separately. No flash or hardware recovery test performed.

## Studio sync detection

Added the opt-in [paired firmware probe](../firmware/README.md#read-only-compatibility-probe). Blood check, 25 tests and build passed. The attached keyboard reported Vial 6, eight layers, VialRGB 1, limit 128, 68 LEDs and no Studio advertisement. The simulated peer passed both orientations and rejected stale, invalid and unavailable replies. Three variants compiled. The display and Rev 2 encoder images with checksums are under `.tools/experimental/sync-v1/`. Positive detection still needs a physical test. No flash or preview changes.

## Gated per-key preview

Added an explicit per-key action on the lighting page. The worker holds one exclusive handle through discovery, LED mapping, frame delivery and restoration. Every frame requires a fresh paired reply. Underlighting uses the neutral swatch. Studio retains the edited draft after stopping.

Blood check, 26 tests and build passed. Run `bash tests/preview.sh` in WSL for the offline worker simulation covering stock rejection, missing peer, brightness, repeated frames, stop and corrupted echo rollback. The physical board continued to report no Studio sync in read-only inspection. No physical direct preview or firmware installation was performed. Verify both halves, underglow and restoration with the experimental pair before treating it as hardware tested.

## Hardware trial preparation

The [read-only Windows check](../firmware/README.md#windows-hardware-trial) verified both cached pairs and found zero label differences across 464 main bindings. The backup has eight encoder layers. The current firmware correctly failed the paired post-install check. No firmware changes were made.

## Studio sync v1 installed

Flashed the left display and right Rev 2 encoder, then returned USB to the left. Both controllers confirmed sync v1. The original 12x6 reader misreported 307 differences because the sync build uses 10x11. Corrected offsets revealed three main differences (left Shift, Ctrl and layer 1 Delete). Vial exports also showed module button, encoder and layout option differences.

Kept the original private backup. Migrated each half's five main rows to columns 0-5 and the first five entries of its sixth row to columns 6-10 of the first row of that half. Other module cells are -1. Restored through Vial with owner approval. A fresh export after reopening Vial matched the migrated file byte for byte. Use the private .tools/sync-readback.vil with this firmware and the original vial-layout.vil for the original matrix. Do not interchange these exports in Vial.

Studio now supports both export shapes. Blood check, 27 tests, build, paired trial, both 464-key comparisons and LED mapping passed. USB on the right was unverified before reconnecting on the left. Physical display, typing, encoder and colour behaviour still need observation.

## Live preview controls

Owner reported the paired hardware trial appeared to work. Added manual layer switching, inheritance and undo while previewing. Four temporary brightness levels scale the HSV value. The ten underside lights share one temporary colour or Off. No profile or firmware changes. New controls await physical confirmation.

Blood check, 29 tests and build passed. One Windows smoke run with 100 selections measured 5.12 ms p95, 201.29 MiB working set and no handle growth during the idle sample. The existing post-interaction issue reproduced at 2000 ms CPU over two seconds. The new executable is installed for the next launch.

## Rendering and idle CPU

Owner confirmed the live lighting controls appeared to work. A separate Studio benchmark with 100 UI Automation selections followed by 60 seconds of idle sampling found the busiest thread started in amdxc64.dll. The default hardware path used about 59 CPU seconds during the minute. The thread location alone does not establish a driver bug.

Selected Blood 0.0.28 software rendering for Studio windows using the process-local BLOOD_UI_FORCE_WARP setting. Launch with --gpu to skip this override. No system graphics preferences changed. Blood check, 29 tests and build passed. With the new default the 60-second run measured 15.625 ms of post-input process CPU time, 109 MiB working set and 7.13 ms selection p95 versus 191.43 MiB and 8.59 ms on the previous path. These are single-machine measurements. Recheck animated and high-DPI workloads separately.

Repeat from the project root using .\studio\measure.ps1 -IdleSeconds 2 -AfterInputSeconds 60 -Runs 1.

## PC profile persistence

Brightness and underglow now follow the palette through editing, Undo, preview, Save as and reopen. Version 3 .halcyon files store brightness steps 1-4 and underglow swatch 0-3 or Off (4). Version 2 and legacy lighting imports default to full brightness and Slate. Vial imports preserve the current palette. Blood check, 31 tests, build and an offline Windows UI test for brightness, underglow and Undo passed.

No keyboard storage changes. In the pinned QMK fork, nvm_eeprom_eeconfig_internal.h includes EECONFIG_USER_DATA_SIZE in EECONFIG_SIZE. nvm_eeprom_via_internal.h defaults VIA_EEPROM_MAGIC_ADDR to that size. Increasing the user block would shift the Vial layout. Verify address boundaries before allocating onboard profiles.

## Onboard prototype and automatic Layer 1

Profile builds passed both host suites and ELF checks. The configured flash size is 2 MiB. Display UF2 ends at 0x1001aa00 and encoder UF2 at 0x10014a00, below the first reserved sector at 0x101fc000. The local pair is in .tools/experimental/profile-v1. The physical flash capacity and sector contents remain unverified. Keep these experimental files separate from the installed sync v1 trial.

Studio check, 32 Blood tests and build passed. Run bash tests/onboard.sh for the offline Windows packet builder to firmware simulation. It verifies unsupported, locked and changed-map rejection, deduplication, simulated reboot and mismatch detection. The existing preview harness also passed. The installed sync v1 pair correctly declined read-only lighting comparison. No profile firmware was flashed or persistent write attempted on hardware.

## Guarded profile preflight

The owner keyboard was still on sync v1 at preflight. All six cached firmware hashes passed and the live main key comparison matched all 464 positions. Added a sector content guard and tests for unrelated data in the record and at the end of the erase sector. Compiled all three variants and checked UF2 boundaries. The onboard transfer, storage, split and preview simulations passed. Blood check, 32 tests and build passed. The new profile requirement rejected the sync-only pair as expected.

## Guarded profile firmware installed

Flashed the verified guarded display and Rev 2 encoder images individually. Returned USB to the left. Both peers confirmed Studio sync v1 and the USB controller advertised onboard profiles v1. The first comparison showed two main key differences on layer 0 and one on layer 1. Restored the approved 10x11 backup through Vial. The subsequent fresh Vial export matched the backup byte for byte and all 464 main labels matched. The profile read command initially found no onboard lighting record.

## Persistent lighting hardware trial

After a physical Vial unlock, Studio saved the test profile on the left USB controller and verified the readback twice. Windows observed USB removal and reconnection. With the apps closed the owner confirmed blue left and purple right returned, the top row turned pink while holding MO(1), and releasing it restored the base colours. A subsequent read-only comparison matched all 69 profile bytes, including quarter brightness and underglow off. Both halves reported sync and all 464 main bindings matched the pre-flash backup. Interrupted writes remain simulation-tested only.

## Save to keyboard in Lighting

The GUI compares the draft with the active controller before offering a background save. Matching profiles skip writing. Cancelling discards the pending transfer and retains the draft. The write rechecks the map, firmware and Vial lock and verifies all profile bytes. Vial still handles physical unlock.

Blood check, 33 tests and build passed. Both offline HID harnesses passed, including simulated GUI confirmation, rejection of duplicate saves and cancellation. Windows UI Automation changed draft brightness, opened the comparison and cancelled. It verified the draft retained 75% brightness and the real onboard test profile still matched. The new GUI write was exercised in simulation only.

## Lily TFT prototype

Blood check, 33 tests and build passed. Windows UI Automation cycled all eight preview layers, wrapped, rotated and returned to the base lighting draft. The display build passed profile, split and TFT host simulations including 1000 idle calls with no additional drawing. Text size was 109384 bytes. The local .tools/experimental/display-v1 UF2 ends at 0x1001ac00, below the lighting region. SHA-256 6b8479366fce6680b3b4a55540d401b2d72e6630b4d897124c8abf8b8cf33674. No hardware flash performed.

## Left display hardware trial

Installed the checksum-verified display-v1 image on the left half only. The owner confirmed the lily and live digit after USB reconnection, plus right-hand typing, lighting and layer switching. The flash reset three main bindings. Restored the approved 10x11 backup through Vial. The new private export matched the backup byte for byte and all 464 main labels matched.

Initial peer checks failed even after reconnect. Subsequent paired verification passed, followed by 10 successful checks out of 10 and matching onboard lighting readback. The cause of the initial failures is unknown. Check again on future cold starts. Physical rotation, wake and custom artwork transfer remain unverified.

## Studio artwork editor

The Display page now edits the 9 by 11 artwork with the four TFT palette colours, one-step undo, Restore lily and Clear artwork. Drawing works in both preview orientations. Send to keyboard checks for HSA1 support, transfers on a background worker and compares all 25 bytes read back. Artwork is temporary on the keyboard and is not yet stored in Studio profiles.

Blood check, 37 tests and build passed. Run bash tests/art.sh in WSL to connect the Windows sender to the TFT handler in RAM. It covers a missing keyboard, unsupported firmware, corrupted and lost replies, reserved bits and a busy transfer. The onboard, preview and TFT simulations also passed. Windows UI Automation covered drawing, undo, clearing, rotated cell mapping and layer changes. Send to keyboard was not pressed and the art-v1 image has not been flashed. Physical transfer remains unverified.

## Artwork hardware trial

Installed the checksum-verified art-v1 image on the left half only. The flash reset three main bindings, as display-v1 did. Peer checks failed until USB was reconnected, then passed 10 out of 10. Restored the backup through Vial. The new private export matched it byte for byte.

The owner drew a pink top row above the lily and sent it from Studio, which reported a verified transfer. The owner confirmed the screen worked as expected and kept working with Studio closed. Follow-up checks passed pairing 5 out of 5, matched all 464 main labels and matched the onboard lighting profile. The lily returning after power loss, sleep and wake, and physical rotation remain unverified.

## Save keys to the keyboard

The Keys editor compares an eight-layer draft with the keyboard, lists each main-key change and asks before writing. The worker rereads all bindings first and stops if they changed since the comparison. It writes only the listed cells, then verifies all 480 matrix cells. A failed save restores the previous bindings and verifies them where the connection allows. Names Studio cannot encode block the whole save. The [pinned firmware](../firmware/README.md#reproduce-the-baseline) accepts single-key writes without a Vial unlock. Encoder bindings, module buttons, macros and settings are not written.

Blood check, 39 tests and build passed. Run bash tests/keys.sh in WSL for the writer simulation on both matrix shapes, covering stale comparisons, lost replies, ignored writes, unplugging and restoration. The artwork, onboard and preview simulations also passed. Windows UI Automation read the real keyboard, showed one Q to Backspace change and cancelled. The keyboard still matched the backup. No key has been written to hardware yet.

### Hardware trial

The owner saved Q as Backspace from Studio and confirmed it on the keyboard. A later read with Vial closed found zero differences across all 464 main bindings, so the undo had also been saved from Studio. Pairing and onboard lighting still matched. Persistence of a Studio key save across a power cycle was not checked separately.

## Right encoder bindings

The Keys editor now covers turning left, turning right and pressing the right encoder on all eight layers. In the pinned sources the module is the second encoder on each half, giving the right module index 3. Its press is matrix row 5, column 6 in the 10x11 layout. Saving uses the same comparison, confirmation, readback and rollback as the main keys. Encoder changes are refused before writing on the original 12x6 firmware, where the positions are not confirmed. Volume, mute, playback and page actions were added to the assignment buttons. Other module buttons remain untouched.

Blood check, 43 tests and build passed. The key writer simulation covers encoder reads, writes, rollback and refusal. The artwork, onboard and preview simulations passed. The release build read all 24 encoder bindings from the keyboard and matched the private backup. Windows UI Automation prepared one encoder change against the keyboard and cancelled. No encoder binding has been written to hardware yet.

### Encoder hardware trial

The owner confirmed encoder changes saved from Studio work on the keyboard. A later read found zero differences across the 464 main bindings and 24 right encoder bindings, so the original actions were also restored. Pairing and onboard lighting still matched. A power cycle between the save and the undo was suggested but not separately confirmed.

## Key picker

Replaced the 17 fixed actions with ten groups covering letters, numbers and symbols, function keys to F24, navigation, numpad, media and browser, mouse, layer and lighting keys. Ctrl, Shift, Alt and Win combine with one ordinary key and clear after assignment. Ctrl+Shift+Win and Shift+Alt+Win have no Vial name and are refused. Names follow the [Vial GUI v6 table](https://github.com/vial-kb/vial-gui/blob/main/src/main/python/keycodes/keycodes_v6.py) so exports stay readable in Vial. Layer-tap, mod-tap, macros and tap dance are displayed or preserved in files but cannot be assigned.

Blood check, 45 tests and build passed, including a round trip for every writable keycode and a check that each plain key is reachable. All four host simulations passed. Windows UI Automation opened every group with no button outside the default window, compared a Ctrl+Home encoder change with the keyboard and cancelled. No keyboard bindings changed.

The private backup contains no macros, combos, tap dances or key overrides, so editing them is low priority.

## Edit keys without a Vial file

Read keyboard now offers Edit these keys, which starts a draft from the 464 main bindings and 24 right encoder bindings. Save as stores that draft in a Studio project, and Save keys to keyboard restores it. The draft is marked as keys only, so Studio does not offer it as a Vial export. Unnamed keycodes read from the keyboard are kept as exact numbers and can be written back. The picker still offers named keys only. A previously open draft returns with Undo binding until the next key edit.

Blood check, 48 tests and build passed, including a simulated backup and restore with an unnamed layer-tap value. All four host simulations passed. Windows UI Automation started from the keyboard with no file open, matched it, prepared one encoder change, cancelled and undid it. The keyboard still matched the private backup. Restoring from a saved Studio project has not been tried on hardware.

## Unlock from Studio

Saving lighting to a locked keyboard now offers Unlock and save. The pinned firmware expects matrix positions 0,5 and 5,5, the 5 and 6 keys, held for 50 polls spaced over 100 ms apart. Studio polls every 150 ms because faster polling restarts the countdown. It refuses firmware that reports other unlock keys. The firmware ignores typing during an unlock and has no cancel command, so the dialog explains this before starting. After unlocking, Studio rechecks the LED map and finishes the confirmed save. Every save attempt that got past the lock check locks the keyboard again and checks the result.

Blood check, 48 tests and build passed. Run bash tests/unlock.sh in WSL for the countdown, early release, unplug, stop and resume simulation. The onboard simulation now covers relocking. The other host simulations passed. On the real keyboard a read-only status query reported locked with the expected keys. Windows UI Automation reached the unlock prompt and cancelled. Lighting and all bindings were unchanged. A physical unlock from Studio has not been tried.

### Unlock hardware trial

The owner unlocked the keyboard from Studio and saved changed lighting. Afterwards the onboard profile matched the original trial file again, all bindings matched the private backup and a read-only query reported the keyboard locked. Vial was not needed.

## Key tester

Test keys unlocks the keyboard with the same 5 and 6 hold, then shows which of the 58 switches and the right encoder press are held or have been detected. It reads switch positions from the firmware matrix, not characters. Results stay in memory and disappear when the test closes. Finishing locks the keyboard and checks the result. The firmware must report Studio sync before an unlock starts, because the matrix shape is confirmed only for those builds. Keys still type during the test, so a stop request within 500 ms of a key change is ignored. Encoder turning is not covered.

Blood check, 49 tests and build passed. The unlock simulation now covers matrix decoding, ignored module bits, stopping, relocking, unplugging and unsupported firmware. The other host simulations passed. Windows UI Automation opened the prompt on the real keyboard and cancelled. The test screen layout was checked with sample data in a throwaway build. No physical key test has been run yet.

### Key test hardware trial

The owner ran the test on the keyboard and reported every key working with no issues. A read-only query afterwards reported the keyboard locked. All bindings and onboard lighting still matched the private copies.

## Select all keys

Lighting and the live per-key preview now have Select all beside Clear selection, plus Ctrl+A. It selects the 58 keys and leaves underglow and brightness alone. Undo reverses a bulk colour change in one step. Blood reports the Windows Ctrl key as cmd in shortcuts.

Blood check, 50 tests and build passed, along with all five host simulations. Windows UI Automation covered the button, Ctrl+A, a bulk colour, Undo and Clear selection. The buttons were not exercised during a live hardware preview.

## Sidebar pages

Replaced the mixed toolbars with Keys, Lighting, Display and Device pages. Each page shows only its own controls and has one Save to keyboard action. Drafts persist between pages. Navigation pauses during a live preview or keyboard read. Reading the keyboard with no layout open now starts a draft directly. The window opens at 1140 by 680. Keyboard write code did not change.

Added tests/ui.ps1, which drives every page and checks that no button is cut off. With -Keyboard it also reads the attached board, prepares one encoder change and cancels. It never confirms a write. Its screenshots showed that comparison ignored encoder changes, so the view now reports keys and encoder actions separately.

## Readable key names

The keyboard, encoder, picker, comparison and save review now use names such as Vol +, Layer 1 and Ctrl+Home. The selected key also shows its exact Vial name. Files and keyboard writes keep the Vial names. Shifted symbols follow the US layout. Unfamiliar values are shown unchanged. Media keys use three picker rows.

Blood check, 52 tests and build passed, including a check that names stay distinct. All five host simulations and tests/ui.ps1 with -Keyboard passed. One measure.ps1 run recorded 6.73 ms selection p95, 112 MiB working set and no idle CPU over five seconds.

## Full colour, backlight controls and visual redesign

The owner asked for RGB control of the keys and backlight, a visible backlight switch and an Apple-inspired look. Lighting now has Keys and Backlight cards, each with a switch, ten presets and colour, strength and brightness sliders. Colours are stored as 24-bit HSV within the board limit. A slider drag is one undo step. Ctrl+Z undoes. The whole-keyboard solid preview is gone because Live preview covers it. Profiles moved to version 4. Older files open unchanged.

The installed firmware still stores four colours and a shared quarter-step brightness. Studio saves only lighting that fits exactly and otherwise writes nothing.

Every page now shares one dark theme, a header with a single primary action, layer pickers and centred confirmations. Keyboard write code did not change.

Blood check, 54 tests, build and all five host simulations passed. tests/ui.ps1 with -Keyboard passed, including a mouse drag posted to the window. The attached board still matched the key backup and saved lighting profile. Selection p95 rose from 6.73 to 14.93 ms in one run because of the slider tracks, with 113 MiB working set and no idle CPU over five seconds. The new colours have not been checked by eye on the keyboard.

## Full-colour onboard lighting

Onboard format 2 stores two finished 68-LED frames instead of four swatches, so any colour, brightness and switch setting can be saved. Studio detects the format. On older firmware it still saves lighting that fits exactly and otherwise writes nothing. An existing format 1 record keeps its look after the update.

The firmware host test covers validation, locking, deduplication, interruption at every byte of a record, and moving from format 1. The onboard simulation runs Studio's sender against format 2 and a format 1 stand-in. The artwork simulation caught a buffer size mismatch in the artwork sender before release. The left display image built as rgb-v1 and its UF2 structure was checked. It has not been flashed. Blood check, 55 tests, build, all five simulations and tests/ui.ps1 with -Keyboard passed.

## Full-colour hardware trial

The owner confirmed live preview with custom colours on art-v1. Installed the checksum-verified rgb-v1 image on the left half only. The flash reset three main bindings and six right encoder actions, and peer checks failed until USB was reconnected. The owner restored the bindings from the private Vial export through Studio, saved custom lighting and power cycled the keyboard, and reported that everything worked as intended.

Follow-up read-only checks passed pairing 5 out of 5, matched all 464 main labels and 24 encoder actions, found the keyboard locked and found HSP2 advertised. The stored colours differ from the old lighting profile as expected. They were not compared with a saved copy of the new design.

The owner had missed the status line when the older firmware refused a custom colour. A lighting save that fails now stays on screen until dismissed. The inspector also names onboard format 2.

## Drag drawing and full-colour artwork

The owner asked to draw by dragging and to use any colour. A stroke now follows the mouse, fills gaps left by fast movement, lifts at the canvas edge and undoes in one step. The canvas squares grew from 24 to 28 points. The Display page has 60 named colours and three sliders. Mixed colours are shown as RGB hex.

Artwork cells are now 24-bit HSV. The HSA2 transfer stages 13 pieces before anything is shown. On HSA1 firmware Studio still sends drawings that use only the lily's four colours and otherwise sends nothing. Studio now uses the firmware's integer HSV conversion for previews.

Found the cause of the binding resets after each flash: Vial's random build ID. Display builds now keep the installed ID. The effect on hardware is unverified.

Blood check, 58 tests, build, all five simulations and the firmware host tests passed. tests/ui.ps1 with -Keyboard passed, including two posted mouse moves drawing nine squares without a gap. The art-v2 image was built and its UF2 structure checked. It has not been flashed. Selection p95 was 15.55 ms with 113 MiB working set and no idle CPU over five seconds.

## Full-colour artwork hardware trial

Installed the checksum-verified art-v2 image on the left half only. With the build ID pinned, all 464 main labels and 24 encoder actions matched straight after the flash, the first update without a binding reset. Peer checks failed until USB was reconnected, as before. The owner then reported that everything works correctly. Artwork is still held in RAM on the keyboard and is lost at power off.

## Keeping drawings

The owner asked why drawings disappear at power off. They were held only in RAM. Studio profiles (version 5) now include the drawing, and Display has a Save to keyboard action that keeps it for startup. Send to keyboard stays as the quick temporary option. Failed sends and saves show a panel until dismissed.

The firmware host tests cover locking, interruption at every byte of a record, unexpected sector contents, corruption and that the lighting record is untouched. The artwork simulation covers older firmware, both readbacks and relocking. Blood check, 60 tests, build, all five simulations and tests/ui.ps1 with -Keyboard passed. The art-v3 image was built and its UF2 structure checked. It has not been flashed, so saving a drawing on hardware is unverified.

## Startup drawing hardware trial

Installed the checksum-verified art-v3 image on the left half only. All bindings survived, and both halves paired straight after the flash without reconnecting USB. The owner saved a drawing to the keyboard and reported that it works as expected.

Next: warn about unsaved changes before closing, check keyboard-only use and 200% scaling, then packaging, recovery and a week of Studio-only use.

## Documentation refresh

Rewrote the README and context library to describe the current app: the four pages, what each save does, file versions, installed firmware, decisions, known gaps and next steps. Updated the feature guide, engineering, design and firmware documents to match. Button names, commands, messages and cached image checksums were checked against the code and files. No code changed, so the test suites were not rerun.

## Unsaved changes

Studio now tracks keys, lighting and the drawing separately against the last version in a file or confirmed on the keyboard. The sidebar names the unsaved parts on every page. Closing with unsaved changes offers Save, Don't save and Cancel. Blood 0.0.28 has no close hook, so dialog.c wraps the window procedure and holds a copy of the project. Saving there writes a temporary file and swaps it in. Keyboard write code did not change.

Blood check, 63 tests, build and all five host simulations passed. tests/ui.ps1 with -Keyboard passed and now covers Cancel, then Save with a check of the written project. A separate run confirmed that Don't save closes, and that an untouched window closes without asking. One measure.ps1 run recorded 15.84 ms selection p95, 112 MiB working set and no idle CPU over five seconds. Clearing the status after a real keyboard save has not been tried on hardware. Opening another file over unsaved changes still does not ask.

### Opening a file

Open... now asks the same question, because opening a layout clears key undo history. It asks about every unsaved part, even though a Vial layout leaves lighting and the drawing in place. Blood check, 63 tests, build, all five simulations and tests/ui.ps1 with -Keyboard passed. The window test covers Cancel and Don't save. Saving from this question uses the code already tested on closing.

## Keyboard focus, contrast and window size

Measured the interface before changing it. Keyboard focus was shown only by a slight change of button shade. White text on blue buttons had a contrast of 4.31, and 3.35 on hover. Controls fell outside windows shorter than the opening size.

Every control now shows a light blue outline when it has focus, using the undocumented pressed_border style. Blue button text is now at least 4.7. Studio opens at 1140 by 640, which should fit a 1440p screen at 200% scaling with a taskbar. The key picker modifiers moved beside the group tabs so that every page fits. Shorter windows scroll, but Blood skips scrolled-out controls when tabbing.

Blood check, 63 tests, build, all five simulations and tests/ui.ps1 with -Keyboard passed. The window test now catches cut-off picker labels, confirmed against a build that had them, and reports real mouse movement during a simulated drag. That movement is the likely cause of two intermittent failures. Before the last spacing changes, one measure.ps1 run recorded 17.01 ms selection p95, 110 MiB working set and no idle CPU over five seconds. Display scaling itself was not changed for these checks.

Before pushing, the documents were checked against these changes. Added a source file map, the window size decision and the outstanding save check.

## Priorities and owner checks

The owner confirmed four checks on the keyboard: the unsaved list clears after saving lighting, the display and lights return after sleep, keys restore from a Studio project, and the whole window fits at 200% scaling.

Reviewed the private key backup for unused Vial features. Macros, combos, tap dance, overrides and tap-hold keys are all empty. The settings match the firmware defaults compared, apart from a tap code delay of 0 where the generic fallback is 10. That is probably set by the build and was not traced further. Milestone 3 is closed and the remaining work is ordered in the feature guide.

## Windows package

Added a per-user installer, uninstaller, lily icon and recovery guide. The packaged build opens no console and carries vcruntime140.dll, which a clean Windows does not have.

On the owner's PC, under a separate test name, install, reinstall, launch from the Start menu shortcut, icon, bundled runtime, refusal to uninstall while open, and uninstall all passed. A user file in the app folder was kept. Blood check, 63 tests, build, all five simulations and tests/ui.ps1 with -Keyboard passed. One earlier window test run stopped because the mouse moved.

In Windows Sandbox the install succeeded but Smart App Control blocked the unsigned app. The protection was left on. The installer now detects it and stops before installing, confirmed in the sandbox. Smart App Control is off on the owner's PC. Running the app on a clean Windows is therefore still unproven.

## Licences and flasher feasibility

Scanned all 73 commits before considering a public repository. Found no private email, credentials, personal paths, backups or firmware images. The keyboard UID in an early script is the shared value from splitkb's public source.

The owner chose MIT for the app and GPL version 3 or later for the firmware. Updated the firmware file headers from GPL-2.0-or-later. Version 0.1.0 was tagged before the licence files were added.

Checked from source that the unlocked firmware accepts a bootloader command, so updating from Studio is feasible. Added the steps to the feature guide. Nothing was flashed.

## Single setup file, version 0.1.1

The owner opened install.ps1 from the 0.1.0 zip, and Windows asked which app to use. Replaced the zip and scripts with one setup program that carries every file, including the MIT licence.

Under a separate test name, these passed on the owner's PC: cancel, quiet install, uninstall, refusal while Studio was open, update from 0.1.0 through the dialogs, opening Studio at the end, and the final uninstall. Blood check, 63 tests, build, all five simulations and tests/ui.ps1 with -Keyboard passed. Setup was not run in Windows Sandbox, where Smart App Control blocks unsigned apps.

## Public repository

The owner made the repository public after a second scan of the full history found no private details. Added a problem report form and a README warning that saving keys on the original firmware is only simulated.

## README images

Added a header, Lighting and Display screenshots, and a credit for Blood with its logo from the MIT-licensed Blood repository. The screenshots use a made-up design, not the owner's.

The 0.1.1 app icon showed the lily in magenta and blue because its stored hue, saturation and brightness values were read as RGB. The icon now matches the app and ships with the next version.

## Readable layer and lighting keys, version 0.1.2

The owner reported that every name in the Layers group was cut short. 28 buttons shared two rows. The group now names each way of changing layer once, beside plain layer numbers. Screen readers hear the full action.

The window test had only checked the group tabs. It now checks every key name in every group, and it fails on the 0.1.1 build. It also found five names cut short in the Lighting group, which now uses two rows.

Blood check, 64 tests, build, all five simulations and tests/ui.ps1 with -Keyboard passed. Setup updated a separate test copy from 0.1.1 to 0.1.2 and removed it.

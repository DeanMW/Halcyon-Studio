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

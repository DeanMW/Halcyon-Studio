# Halcyon Studio

A Windows configurator for the splitkb Halcyon Lily58 rev2. The goal is to retire the Vial desktop app while keeping the keyboard usable throughout development.

**Phase 0 · Blood feasibility**. [Lighting and display prototype](studio/main.blood) for Windows x64. Portable [Studio profiles](studio/profile.blood) and Windows HID detection. Studio checks for a Lily58 rev2 at launch. Choose **Refresh devices** after connecting or disconnecting. Detection reflects the last scan. Edits stay local until you enable **Preview on keyboard**. [Build and test instructions](docs/engineering.md).

Run the local build with `.\studio\studio.exe`. Select keys, choose a swatch, then click **Base layer** to switch to **Layer 1**. Try a different colour, **Use base colour** and **Undo**. Build first on a fresh checkout.

## Read keyboard

Close other configurators and stop live lighting preview. Select **Read keyboard** to fetch a read-only snapshot of all 58 main switches across eight layers. Click **Keyboard layer** to cycle layers and select a key to inspect it. **Read again** refreshes the snapshot. **Back to draft** returns to the editor without replacing the draft.

Open an eight-layer Vial layout or a Studio project containing one before reading to compare bindings. Rose highlights differences. **Next difference** moves across layers. Comparison uses labels, so aliases and unsupported codes shown as raw numbers may differ even when behaviour is equivalent. This is not a full backup. Module keys, encoder actions, macros, lighting and settings are excluded.

From the repository root, run `.\studio\studio.exe --compare-layout "path\to\backup.vil"`. Exit codes are 0 for matching labels, 2 for differences and 1 for an error.

## Layout files

- **Open...** accepts a Lily58 rev2 Vial v1 backup, a Studio project or a legacy lighting JSON file. The old default is `%LOCALAPPDATA%\Halcyon Studio\lighting.json`.
- Importing a **.vil** keeps your palette. Click **Vial layer** to cycle through imported layers. Select one key to inspect its full binding. The Vial layer selector changes labels independently of the two lighting layers. Opening a file never programs keys or runs macros.
- **Save as...** writes a named **.halcyon** JSON project to your chosen folder. It includes both palettes and the exact imported Vial text when present. Save separate projects for different layouts. Opening a project replaces the current layout and colours. Use **Undo** for the palette and **Undo binding** for the most recent key edit. Opening another layout clears key undo history.
- **Export Vial copy...** writes the current layout to a new **.vil** path. Studio colours are only in the Studio project. Keep both file types private because backups can contain macros and identifiers.

### Edit bindings offline

Open a Vial layout or a project with an embedded layout, click **Edit keys**, choose the Vial layer and select a key. Choose a common action or select a source key, click **Copy binding**, then choose the target key and click **Assign**. You can switch layers between copying and assigning. **Transparent** lets lower layers supply the action. **Disabled** blocks it. Replacing a momentary layer key requires a second click.

**Save as...** keeps the edited layout and lighting together. **Export Vial copy...** makes a separate layout for Vial. Only the edited key tokens change. The original backup stays untouched. Studio does not send binding edits to the keyboard.

Validate a file without opening the GUI with `.\studio\studio.exe --check-layout "path\to\backup.vil"`. The validator checks main-key layout structure, not every Vial setting or firmware compatibility.

Choose **Display preview** for a built-in lily with a layer indicator. Switch layers or rotate the sample. This simulates the [135 by 240 TFT](https://splitkb.com/products/halcyon-tft-lcd-display-module) using RGB565 colours. Artwork import, hardware upload and saving orientation are outside this prototype.

## Live keyboard lighting

Close Vial and other configurators. Click **Preview on keyboard**, select keys and choose a colour. The full current palette replaces the effect temporarily. Layer selection in Studio chooses the simulated layer. **Save profile** still saves only to this PC. Switch back to **Stop preview** or close normally to restore the previous effect. Underlighting may change while direct mode is active. If restoration fails after a crash or unplug, reconnect the keyboard to reload stored settings.

The configuration interface is exclusive during preview. Studio requires a compatible 68-LED map, skips underglow writes and refuses a pre-existing direct session because its colours cannot be read back. No firmware flashing or onboard save is performed.

## Start here

1. Read the [project context](docs/context.md) for what we know and what needs checking.
2. Follow the [feature guide](docs/features.md) in order. Start with phase 0 offline. Establish recovery before device changes.
3. Use the [design brief](docs/design.md) for every screen, starting with the first prototype.
4. Follow the [engineering and test plan](docs/engineering.md) for implementation and verification.
5. Record results in the [project log](docs/log.md). Check off a step only when its acceptance test passes.

## What counts as finished?

A user can connect, customize every feature they rely on, back up, restore and troubleshoot the board from Studio with Vial closed and uninstalled. Typing and saved onboard features work after quitting Studio. PC-driven features clearly indicate when they need the app.

Replacing the Vial application is the goal. Whether to remove Vial firmware support is a separate decision after migration and recovery have been tested.

## Inspect installed firmware

Close other configurators and run `.\studio\studio.exe --inspect` from the project root. With one matching Lily58 attached, this sends fixed getter requests over the configuration interface. It reads Vial 6 capabilities without saving settings, changing lighting or printing the keyboard UID. Normal GUI launch still uses only Windows metadata.

Run `.\studio\studio.exe --led-map` to enumerate the firmware LED metadata and show the editor position ID, sample label and zero-based LED index. Labels come from the sample layout, not the current keymap. Studio rejects partial or ambiguous mappings. Neither inspection command sets colours or writes profiles.

# Halcyon Studio

A Windows configurator for the splitkb Halcyon Lily58 rev2. The goal is to retire the Vial desktop app while keeping the keyboard usable throughout development.

[Project progress and remaining milestones](docs/features.md#progress-toward-replacing-vial). [Lighting and display prototype](studio/main.blood) for Windows x64. Portable [Studio profiles](studio/profile.blood) and Windows HID detection. Studio checks for a Lily58 rev2 at launch. The sidebar has **Keys**, **Lighting**, **Display** and **Device** pages. In **Device**, choose **Refresh devices** after connecting or disconnecting. Detection reflects the last scan. Per-key edits stay local until you explicitly preview them on compatible firmware. [Build and test instructions](docs/engineering.md).

Run the local build with `.\studio\studio.exe`. In **Lighting**, the **Keys** and **Backlight** cards each have a switch, colour presets, and colour, strength and brightness sliders. Key colours apply to the selected keys, or to every key when nothing is selected. Ctrl+A selects all and Ctrl+Z undoes. Choose **Layer 1** to give keys a different colour on that layer, or **Use base colour** to follow the base again. Build first on a fresh checkout.

## Read keyboard

Close other configurators and stop live lighting preview. In **Keys**, select **Read keyboard** to load all 58 main switches across eight layers and the right encoder. With no layout open this starts a draft directly. With one open, **Compare with keyboard** shows a read-only snapshot instead. Click **Keyboard layer** to cycle layers and select a key to inspect it. **Read again** refreshes the snapshot. **Back to editing** returns to the editor without replacing the draft. **Edit these keys** starts a new draft from the keyboard, so no Vial file is needed. If a draft was open, **Undo binding** brings it back until the next key edit.

Open an eight-layer Vial layout or a Studio project containing one before reading to compare bindings. Rose highlights differences. **Next difference** moves across layers. Comparison uses labels, so aliases and unsupported codes shown as raw numbers may differ even when behaviour is equivalent. The comparison counts key and encoder differences separately. The draft includes the right encoder on Studio sync firmware. Macros, lighting, settings and other module buttons are excluded.

From the repository root, run `.\studio\studio.exe --compare-layout "path\to\backup.vil"`. Exit codes are 0 for matching labels, 2 for differences and 1 for an error.

## Layout files

- **Open...** accepts a Lily58 rev2 Vial v1 backup, a Studio project or a legacy lighting JSON file. The old default is `%LOCALAPPDATA%\Halcyon Studio\lighting.json`.
- Importing a **.vil** keeps your palette. Use the **Layer** picker to switch layers. Select one key to inspect its full binding. The key layer selector changes labels independently of the two lighting layers. Opening a file never programs keys or runs macros.
- **Save as...** writes a named **.halcyon** JSON project to your chosen folder. It includes both palettes and the exact imported Vial text when present. Save separate projects for different layouts. Opening a project replaces the current layout and colours. Use **Undo** for the palette and **Undo binding** for the most recent key edit. Opening another layout clears key undo history.
- **Export Vial copy...** writes the current layout to a new **.vil** path. Studio colours are only in the Studio project. Keep both file types private because backups can contain macros and identifiers.

### Edit and save keys

Open the **Keys** page and choose **Read keyboard**, or open a Vial layout or Studio project. Choose the key layer and select a key or a right encoder action. Pick an action from the groups, optionally with Ctrl, Shift, Alt or Win, or select a source key, click **Copy binding**, then choose the target key and click **Assign**. You can switch layers between copying and assigning. **Transparent** lets lower layers supply the action. **Disabled** blocks it. Replacing a momentary layer key requires a second click.

**Save as...** keeps the edited layout and lighting together. **Export Vial copy...** makes a separate layout for Vial. Only the edited key tokens change. The original backup stays untouched.

**Save to keyboard** on the Keys page compares the draft with the keyboard and lists every change. Nothing is written until you choose **Save keys**. Studio then verifies the result and restores the previous bindings if the save fails. No Vial unlock is needed.

To back up keys without Vial, read the keyboard, then choose **Save as...**. To restore, open that project and choose **Save to keyboard** on the Keys page. This backup covers the main keys and right encoder only. It cannot be exported to Vial, so keep a Vial export for macros and settings.

Validate a file without opening the GUI with `.\studio\studio.exe --check-layout "path\to\backup.vil"`. The validator checks main-key layout structure, not every Vial setting or firmware compatibility.

Open **Display** to draw on the 9 by 11 canvas. Click a square or drag across several. Pick any colour from the palette or mix one with the colour, strength and brightness sliders. **Undo** reverses a whole stroke. The **Layer** picker and **Rotate preview** change only the on-screen preview of the [135 by 240 TFT](https://splitkb.com/products/halcyon-tft-lcd-display-module), which is shown in RGB565 colours.

**Send to keyboard** shows the drawing on the left screen and checks it by reading it back. It stays until power is lost. **Save to keyboard** also keeps it as the startup drawing, after a confirmation and the same 5 and 6 key unlock as lighting. Saving needs the art-v3 firmware. Any colour needs art-v2 or later. See the [left-display firmware](firmware/README.md#left-display-trial) notes. Earlier artwork firmware accepts only the lily's four colours, and Studio sends nothing else to it. **Save as...** keeps the drawing in your Studio profile with the lighting and keys.

## Live keyboard lighting

Close Vial and other configurators, then turn on **Live preview** in Lighting. It needs Studio sync v1 on both halves. Studio checks the pair and LED map before changing anything. Every colour, slider, switch and layer change then shows on the keyboard. Turning it off, or closing the window normally, restores the previous lighting and keeps your edits in the draft. Reconnect USB if the application was interrupted.

**Save as...** stores the full lighting and drawing in a version 5 Studio profile on your PC. Versions 2 to 4 and legacy lighting files still open with the same colours and leave the current drawing in place. Older Studio builds cannot open version 5. Live preview never writes to flash or EEPROM.

## Inspect installed firmware

Close other configurators and run `.\studio\studio.exe --inspect` from the project root. With one matching Lily58 attached, this sends fixed getter requests over the configuration interface. It reads Vial 6 capabilities without saving settings, changing lighting or printing the keyboard UID. Normal GUI launch still uses only Windows metadata.

The inspector reports **Studio sync v1 on both halves** only when experimental firmware receives a matching peer reply. **Studio sync not advertised** includes stock firmware and earlier experiments. **Studio sync peer unverified** means the USB controller supports the probe but could not confirm the opposite half. Inspection alone never enables preview.

Run `.\studio\studio.exe --led-map` to enumerate the firmware LED metadata and show the editor position ID, sample label and zero-based LED index. Labels come from the sample layout, not the current keymap. Studio rejects partial or ambiguous mappings. Neither inspection command sets colours or writes profiles.

## Test keys

Use USB on the left display half and close Vial. In **Device**, choose **Test keys**, then **Unlock and test**, and hold the 5 and 6 keys for about eight seconds. Typing is paused until the unlock finishes. Press each key and the right encoder. Pink keys are held and blue keys have been detected. Keys still type and open menus during the test. Click **Finish and lock** with the mouse to end it. Results are not saved.

## Save lighting to the keyboard

Use USB on the left display half. Open your intended profile or set the lighting in Studio. Stop any preview, then select **Save to keyboard** in Lighting. Studio compares the current draft with the onboard record. Matching settings skip the write. When they differ, review the summary. The full-colour firmware (rgb-v1) stores any colour, brightness and switch setting. Earlier firmware stores only Slate, Ocean, Iris, Rose and off, at one shared brightness of 25, 50, 75 or 100%. There Studio refuses to save anything else instead of approximating it.

Choose **Cancel** to keep editing without writing. To proceed, close Vial and choose **Save lighting**. If the keyboard is locked, choose **Unlock and save** and hold the 5 and 6 keys for about eight seconds. Typing is paused until the unlock finishes. The firmware has no cancel command, so unplug the keyboard to stop partway. Keep USB connected until Studio confirms readback. Studio locks the keyboard again after the save. Key bindings and PC files are untouched. Use **Save as...** separately for a PC copy.

## Experimental onboard lighting commands

These require the [profile firmware](firmware/README.md#experimental-onboard-lighting). Sync-only firmware supports temporary previews. The guarded profile pair is installed on the owner’s Lily58 with USB on the left. Check for onboard support with `--inspect` before saving. No flash is performed by Studio.

Use `.\studio\studio.exe --compare-lighting "path to profile.halcyon"` to compare the stored lighting record with a Studio file. The experimental `--save-lighting` command with the same argument stages lighting only, commits it and compares all 69 bytes. It requires the user to unlock the keyboard in Vial and close the configurator first. Relock after the operation. Keep USB on the left display controller, which holds the record. A successful readback still needs a power-cycle check. Ordinary Save as continues to write only to the PC.

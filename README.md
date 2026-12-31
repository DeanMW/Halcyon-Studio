# Halcyon Studio

A Windows configurator for the splitkb Halcyon Lily58 rev2. The goal is to retire the Vial desktop app while keeping the keyboard usable throughout development.

[Project progress and remaining milestones](docs/features.md#progress-toward-replacing-vial). [Lighting and display prototype](studio/main.blood) for Windows x64. Portable [Studio profiles](studio/profile.blood) and Windows HID detection. Studio checks for a Lily58 rev2 at launch. The sidebar has **Keys**, **Lighting**, **Display** and **Device** pages. In **Device**, choose **Refresh devices** after connecting or disconnecting. Detection reflects the last scan. Per-key edits stay local until you explicitly preview them on compatible firmware. **Preview solid colour** temporarily changes the whole keyboard. [Build and test instructions](docs/engineering.md).

Run the local build with `.\studio\studio.exe`. Select keys, or use **Select all** or Ctrl+A, choose a swatch, then click **Base layer** to switch to **Layer 1**. Try a different colour, **Use base colour** and **Undo**. Build first on a fresh checkout.

## Read keyboard

Close other configurators and stop live lighting preview. In **Keys**, select **Read keyboard** to load all 58 main switches across eight layers and the right encoder. With no layout open this starts a draft directly. With one open, **Compare with keyboard** shows a read-only snapshot instead. Click **Keyboard layer** to cycle layers and select a key to inspect it. **Read again** refreshes the snapshot. **Back to editing** returns to the editor without replacing the draft. **Edit these keys** starts a new draft from the keyboard, so no Vial file is needed. If a draft was open, **Undo binding** brings it back until the next key edit.

Open an eight-layer Vial layout or a Studio project containing one before reading to compare bindings. Rose highlights differences. **Next difference** moves across layers. Comparison uses labels, so aliases and unsupported codes shown as raw numbers may differ even when behaviour is equivalent. The comparison counts key and encoder differences separately. The draft includes the right encoder on Studio sync firmware. Macros, lighting, settings and other module buttons are excluded.

From the repository root, run `.\studio\studio.exe --compare-layout "path\to\backup.vil"`. Exit codes are 0 for matching labels, 2 for differences and 1 for an error.

## Layout files

- **Open...** accepts a Lily58 rev2 Vial v1 backup, a Studio project or a legacy lighting JSON file. The old default is `%LOCALAPPDATA%\Halcyon Studio\lighting.json`.
- Importing a **.vil** keeps your palette. Click **Key layer** to cycle through imported layers. Select one key to inspect its full binding. The key layer selector changes labels independently of the two lighting layers. Opening a file never programs keys or runs macros.
- **Save as...** writes a named **.halcyon** JSON project to your chosen folder. It includes both palettes and the exact imported Vial text when present. Save separate projects for different layouts. Opening a project replaces the current layout and colours. Use **Undo** for the palette and **Undo binding** for the most recent key edit. Opening another layout clears key undo history.
- **Export Vial copy...** writes the current layout to a new **.vil** path. Studio colours are only in the Studio project. Keep both file types private because backups can contain macros and identifiers.

### Edit and save keys

Open the **Keys** page and choose **Read keyboard**, or open a Vial layout or Studio project. Choose the key layer and select a key or a right encoder action. Pick an action from the groups, optionally with Ctrl, Shift, Alt or Win, or select a source key, click **Copy binding**, then choose the target key and click **Assign**. You can switch layers between copying and assigning. **Transparent** lets lower layers supply the action. **Disabled** blocks it. Replacing a momentary layer key requires a second click.

**Save as...** keeps the edited layout and lighting together. **Export Vial copy...** makes a separate layout for Vial. Only the edited key tokens change. The original backup stays untouched.

**Save to keyboard** on the Keys page compares the draft with the keyboard and lists every change. Nothing is written until you choose **Save keys**. Studio then verifies the result and restores the previous bindings if the save fails. No Vial unlock is needed.

To back up keys without Vial, read the keyboard, then choose **Save as...**. To restore, open that project and choose **Save to keyboard** on the Keys page. This backup covers the main keys and right encoder only. It cannot be exported to Vial, so keep a Vial export for macros and settings.

Validate a file without opening the GUI with `.\studio\studio.exe --check-layout "path\to\backup.vil"`. The validator checks main-key layout structure, not every Vial setting or firmware compatibility.

Open **Display** for a built-in lily with a layer indicator. Click **Preview layer** to cycle 0 through 7 independently of the lighting draft, or rotate the sample. The [left-display firmware](firmware/README.md#left-display-trial) installed on the owner’s keyboard draws the same artwork in portrait orientation and follows the active layer without Studio running. This simulates the [135 by 240 TFT](https://splitkb.com/products/halcyon-tft-lcd-display-module) using RGB565 colours. Artwork import, hardware upload and saving orientation are outside this prototype.

## Live keyboard lighting

Close Vial and other configurators. Choose **Preview solid colour** in Lighting. Select a swatch to temporarily apply one colour across the keyboard. No key selection is needed. Studio checks the mode and HSV reported by the USB controller. **Stop preview** or normal window close restores the previous effect. Reconnect USB if the application was interrupted.

**Preview per key** is experimental and requires Studio sync v1 on both halves. Studio checks the pair and LED map before changing lighting. Stock firmware keeps its current lighting. Select keys and choose swatches to edit live. Switch between Base layer and Layer 1 manually. Undo and Use base colour work during preview. Brightness cycles through 100%, 75%, 50% and 25% of the swatch values. Underglow cycles all ten underside LEDs through Slate, Ocean, Iris, Rose and Off. Both controls are available offline and remain in the draft when preview ends. **Save as** stores them in a version 3 Studio profile on your PC. Earlier profiles open at 100% with Slate underglow. Stopping restores the previous keyboard effect and keeps your edits in the draft. Save the profile separately. Studio never flashes firmware or saves lighting to EEPROM.

## Inspect installed firmware

Close other configurators and run `.\studio\studio.exe --inspect` from the project root. With one matching Lily58 attached, this sends fixed getter requests over the configuration interface. It reads Vial 6 capabilities without saving settings, changing lighting or printing the keyboard UID. Normal GUI launch still uses only Windows metadata.

The inspector reports **Studio sync v1 on both halves** only when experimental firmware receives a matching peer reply. **Studio sync not advertised** includes stock firmware and earlier experiments. **Studio sync peer unverified** means the USB controller supports the probe but could not confirm the opposite half. Inspection alone never enables preview.

Run `.\studio\studio.exe --led-map` to enumerate the firmware LED metadata and show the editor position ID, sample label and zero-based LED index. Labels come from the sample layout, not the current keymap. Studio rejects partial or ambiguous mappings. Neither inspection command sets colours or writes profiles.

## Test keys

Use USB on the left display half and close Vial. In **Device**, choose **Test keys**, then **Unlock and test**, and hold the 5 and 6 keys for about eight seconds. Typing is paused until the unlock finishes. Press each key and the right encoder. Pink keys are held and blue keys have been detected. Keys still type and open menus during the test. Click **Finish and lock** with the mouse to end it. Results are not saved.

## Save lighting to the keyboard

Use USB on the left display half. Open your intended profile or set the lighting in Studio. Stop any preview, then select **Save to keyboard** in Lighting. Studio compares the current draft with the onboard record. Matching settings skip the write. When they differ, review the brightness and underglow. Both the base palette and Layer 1 overrides will be saved.

Choose **Cancel** to keep editing without writing. To proceed, close Vial and choose **Save lighting**. If the keyboard is locked, choose **Unlock and save** and hold the 5 and 6 keys for about eight seconds. Typing is paused until the unlock finishes. The firmware has no cancel command, so unplug the keyboard to stop partway. Keep USB connected until Studio confirms readback. Studio locks the keyboard again after the save. Key bindings and PC files are untouched. Use **Save as...** separately for a PC copy.

## Experimental onboard lighting commands

These require the [profile firmware](firmware/README.md#experimental-onboard-lighting). Sync-only firmware supports temporary previews. The guarded profile pair is installed on the owner’s Lily58 with USB on the left. Check for onboard support with `--inspect` before saving. No flash is performed by Studio.

Use `.\studio\studio.exe --compare-lighting "path to profile.halcyon"` to compare the stored lighting record with a Studio file. The experimental `--save-lighting` command with the same argument stages lighting only, commits it and compares all 69 bytes. It requires the user to unlock the keyboard in Vial and close the configurator first. Relock after the operation. Keep USB on the left display controller, which holds the record. A successful readback still needs a power-cycle check. Ordinary Save as continues to write only to the PC.

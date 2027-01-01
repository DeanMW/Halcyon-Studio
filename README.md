<h1 align="center"><img src="docs/images/header.svg" alt="Halcyon Studio" width="100%"></h1>

<p align="center">
  <a href="https://github.com/DeanMW/Halcyon-Studio/releases">Download</a> ·
  <a href="#get-started">Get started</a> ·
  <a href="docs/recovery.md">Recovery guide</a> ·
  <a href="https://github.com/DeanMW/Halcyon-Studio/issues/new/choose">Report a problem</a>
</p>

A Windows app for customizing the splitkb Halcyon Lily58 rev2. It edits keys, lighting and the left display, and is meant to replace the Vial desktop app. Everything saved to the keyboard keeps working with Studio closed.

![The Lighting page, with every key coloured from violet to orange](docs/images/lighting.png)

<details>
<summary>See the Display page</summary>

![The Display page, with a pixel lily, the layer digit and the colour palette](docs/images/display.png)

</details>

## Status

As of 2027-01-01 Studio is an early test version. It has been tested on one PC and one keyboard. See [progress and remaining milestones](docs/features.md#progress-toward-replacing-vial).

| Page | What it does |
| --- | --- |
| **Keys** | Read, edit, back up and save 58 main keys and the right encoder on eight layers |
| **Lighting** | Any colour per key, with a separate backlight, Layer 1 colours, live preview and onboard saving |
| **Display** | Draw in any colour on the left screen and keep the drawing as the startup picture |
| **Device** | Find the keyboard and test every key |

Macros, combos, tap dance, key overrides and Vial's other settings are not editable in Studio.

**Before you rely on it**

- Saving keys on the original splitkb firmware has only been tested in simulation. Export a Vial backup first.
- Keep a full Vial export somewhere safe. Studio's own key backup leaves out macros and settings.
- Full-colour saving and drawings need [custom firmware](firmware/README.md#installed-builds) on the left half. It is not published yet.

## Get started

### Install

1. Download **Halcyon-Studio-Setup** from the [latest release](https://github.com/DeanMW/Halcyon-Studio/releases).
2. Double-click it and choose **OK**. No administrator rights are needed.
3. Open **Halcyon Studio** from the Start menu. Uninstall it from Windows Settings. Saved files and the keyboard stay as they are.

Running a newer setup updates the app. Setup and the app are not code signed, so Windows may show "Windows protected your PC". Choose **More info**, then **Run anyway**. Where Smart App Control is on, Windows blocks them completely.

To build the package yourself, install the [build tools](docs/engineering.md) and run `powershell -ExecutionPolicy Bypass -File installer\build.ps1`. It writes the setup file to `dist`. For development, run `.\studio\studio.exe` from the repository root.

### First use

1. Connect USB to the **left** half and close Vial and other configurators.
2. Studio looks for a Lily58 rev2 when it starts. If you connect one later, open **Device** and choose **Refresh devices**.
3. Choose **Read keyboard** to edit your current keys, or **Open...** for a saved file.

You can use the mouse, or press Tab to move between controls and Enter or Space to press them. A light blue outline shows where you are. Arrow keys move sliders. Tab skips anything scrolled out of view, so keep the window at its opening size or larger.

Edits stay on your PC until you save them to the keyboard or turn on **Live preview**.

### Unsaved changes

The sidebar lists what is not saved yet: keys, lighting or the drawing. A part counts as saved once it is in a file, or Studio has confirmed it on the keyboard. **Live preview** and **Send to keyboard** do not count because they are temporary.

If you close Studio or choose **Open...** with unsaved changes, it offers **Save...**, **Don't save** and **Cancel**. Shutting down Windows or ending the app from Task Manager can still lose them.

### What each save does

| Action | Where it goes | After power loss |
| --- | --- | --- |
| **Save as...** | A Studio project on your PC with lighting, drawing and any open keys | Kept |
| **Save to keyboard** on Keys | Key and encoder bindings on the keyboard | Kept |
| **Save to keyboard** on Lighting | Startup lighting on the keyboard | Kept |
| **Save to keyboard** on Display | Startup drawing on the keyboard | Kept |
| **Live preview** on Lighting | Shown on the keyboard only | Lost |
| **Send to keyboard** on Display | Shown on the left screen only | Lost |

### Unlocking

Saving lighting or a drawing, and testing keys, needs the keyboard unlocked. Studio offers this when needed. Hold the **5** and **6** keys for about eight seconds. Typing is paused until the unlock finishes, and the firmware has no cancel command, so unplug the keyboard to stop partway. Studio locks the keyboard again afterwards. Saving keys needs no unlock.

## Keys

Choose **Read keyboard** to load all 58 main keys and the right encoder across eight layers. With no layout open this starts a draft directly. With one open, **Compare with keyboard** shows a read-only comparison instead.

Under **Layers** in the key picker, choose how the key changes layer, then the layer number:

| Choice | What the key does |
| --- | --- |
| **While held** | Uses the layer until you let go |
| **On / off** | Turns the layer on, then off when pressed again |
| **Next key only** | Uses the layer for the next key you press |
| **Switch to** | Moves to that layer and stays there |

- Use the **Layer** picker to switch layers. This does not change the lighting layer.
- Differences are highlighted, and keys and encoder actions are counted separately. **Next difference** moves across layers.
- **Read again** refreshes the comparison. **Back to editing** returns to your draft unchanged.
- **Edit these keys** starts a new draft from the keyboard. **Undo binding** brings back the earlier draft until the next key edit.

Comparison uses labels, so aliases and unsupported codes shown as raw numbers may differ even when they behave the same.

### Edit and save

1. Select a key, or **Turn left**, **Turn right** or **Press** in the **Right encoder** row.
2. Pick an action from the groups: Common, Letters, Numbers, Function, Nav, Numpad, Media, Layers, Mouse or Lighting. Add Ctrl, Shift, Alt or Win if you want a shortcut.
3. Choose **Save to keyboard** and review the list of changes.
4. Choose **Save keys**. Nothing is written before this. Studio checks the result and restores the previous bindings if the save fails.

To reuse a binding, select its key, choose **Copy binding**, select the target and choose **Assign**. You can switch layers in between. **Transparent** lets a lower layer supply the action. **Disabled** blocks it. Replacing a momentary layer key needs a second click, because it may be the only way to reach that layer.

Actions show readable names such as Vol + or Layer 1. The selected key also shows its exact Vial name. Ctrl+Shift+Win and Shift+Alt+Win are unavailable because Vial has no name for them. Keys that act differently when tapped and held cannot be assigned yet. Existing ones are kept.

### Back up and restore

Read the keyboard, then choose **Save as...**. To restore, open that project and choose **Save to keyboard** on the Keys page. You can restore from a Vial backup the same way.

A backup made from the keyboard covers the main keys and right encoder only. Macros, settings and other module buttons are excluded, and it cannot be exported to Vial.

## Lighting

The **Keys** and **Backlight** cards each have a switch, ten presets, and colour, strength and brightness sliders. The backlight is the glow from the ten LEDs underneath.

- Key colours apply to the selected keys, or to every key when nothing is selected. **Select all** and Ctrl+A select every key and leave the backlight alone.
- Choose **Layer 1** to give keys different colours while that layer is held. **Use base colour** makes them follow the base again.
- **Undo** and Ctrl+Z step back one change. A whole slider drag counts as one.

**Live preview** shows every change on the keyboard as you make it. It needs Studio sync firmware on both halves. Turning it off or closing Studio normally restores the previous lighting and keeps your draft. It never writes to permanent storage. If Studio is interrupted, reconnect USB.

### Save lighting

Turn off **Live preview**, then choose **Save to keyboard**. Studio compares the draft with the keyboard and skips the write if they match. Otherwise review the summary, choose **Save lighting** and unlock if asked. Keep USB connected until Studio confirms the result.

A save that fails shows a panel until you dismiss it, and your draft stays open. Older firmware stores only four colours at one shared quarter-step brightness. Studio refuses anything else there instead of approximating it.

## Display

Draw on the 9 by 11 canvas for the left screen. Click a square or drag across several. Pick from 60 colours or mix any other with the colour, strength and brightness sliders.

- **Undo** reverses a whole stroke.
- **Restore lily** brings back the built-in picture. **Clear artwork** empties the canvas.
- The **Layer** picker and **Rotate preview** change only the on-screen preview. The keyboard always shows its own active layer number.

Choose **Send to keyboard** for a quick look, or **Save to keyboard** and then **Save drawing** to show it at startup. Studio reads the drawing back to check it. To return to the built-in picture, choose **Restore lily** and save again.

Colours may look slightly different on the [135 by 240 screen](https://splitkb.com/products/halcyon-tft-lcd-display-module) than on your monitor. Startup drawings need art-v3 firmware and full colour needs art-v2 or later. Earlier artwork firmware accepts only the lily's four colours.

## Device

**Refresh devices** looks for the keyboard again.

**Test keys** checks that every key registers. Choose **Unlock and test**, unlock the keyboard, then press each key and the right encoder. Held keys are pink and detected keys are blue. Turning the encoder is not tested. Keys still type and open menus during the test, so finish by clicking **Finish and lock** with the mouse. Results are not saved.

## Files

| File | Contents |
| --- | --- |
| **.halcyon** Studio project | Lighting, drawing and, when open, the keys or exact Vial backup |
| **.vil** Vial backup | A full Vial layout. **Export Vial copy...** writes your edits to a new file and changes only the edited keys |

- **Open...** accepts both, plus lighting files from early Studio builds. Opening a file never changes the keyboard.
- Opening a project replaces the current layout, colours and drawing. Projects from before version 5 have no drawing and leave the current one in place.
- Opening a Vial backup keeps your current colours. **Export Vial copy...** appears only for layouts that came from a Vial file.
- Studio writes version 5 projects. Older Studio builds cannot open them.

Keep both file types private. Backups can contain macros and identifiers. Git ignores them in this repository.

## Command line

Close other configurators first. Run these from the repository root. Only `--save-lighting` writes to the keyboard.

| Command | Purpose |
| --- | --- |
| `.\studio\studio.exe --inspect` | Show capabilities and Studio firmware support without printing the keyboard UID |
| `.\studio\studio.exe --led-map` | List each LED with its editor position and sample label |
| `.\studio\studio.exe --check-layout "backup.vil"` | Check a layout file's main-key structure |
| `.\studio\studio.exe --compare-layout "backup.vil"` | Compare main keys and the right encoder with a file. Exit code 0 matches, 2 differs, 1 is an error |
| `.\studio\studio.exe --compare-lighting "profile.halcyon"` | Compare saved lighting with a project. Exit code 0 matches |
| `.\studio\studio.exe --save-lighting "profile.halcyon"` | Save lighting to a keyboard that is already unlocked. Use the app instead unless you are testing |

`--inspect` describes the firmware like this.

| Message | Meaning |
| --- | --- |
| Studio sync not advertised | Stock firmware or an early experiment |
| Studio sync peer unverified | The other half did not answer. Reconnect USB on the left and try again |
| Studio sync v1 on both halves | Live preview is available |
| Onboard profiles v1 | Four-colour lighting can be saved |
| Onboard profiles v2 | Any colour can be saved |

## Report a problem

[Open an issue](https://github.com/DeanMW/Halcyon-Studio/issues/new/choose) and fill in the form. Issues are public, so do not attach Vial backups or Studio projects. They can contain macros with private text. If the keyboard is not working properly, try the [recovery guide](docs/recovery.md) first.

## Project documents

- [Context library](docs/context.md): current state, decisions and hardware facts
- [Feature guide](docs/features.md): progress and what comes next
- [Design brief](docs/design.md): how Studio should look and feel
- [Engineering and verification](docs/engineering.md): building and testing
- [Recovery guide](docs/recovery.md): what to do when something goes wrong
- [Firmware](firmware/README.md): builds, installation, recovery and formats
- [Log](docs/log.md): what was done and tested, in order

## Built with Blood

<a href="https://blood-lang.org"><img src="docs/images/blood.svg" alt="Blood" width="160"></a>

The app is written in [Blood](https://blood-lang.org), using its native UI library, with C for keyboard access. Halcyon Studio is an independent project and is not affiliated with Blood or splitkb.

## Licences

- The Studio app and everything outside `firmware` use the [MIT License](LICENSE).
- Everything in `firmware` uses the [GNU GPL, version 3 or later](firmware/LICENSE), because it extends QMK, Vial and splitkb code. Built firmware images are covered by the GPL too.
- The package also contains Blood and its third-party notices, and Microsoft's Visual C++ runtime under its own terms.
- The Blood logo comes from the [Blood repository](https://github.com/anomalyco/blood), which uses the MIT License, copyright (c) 2026 Anomaly.

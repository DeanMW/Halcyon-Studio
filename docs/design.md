# Studio design brief

[Home](../README.md) · [Feature guide](features.md)

## What is built

This brief describes the goal. As of 2027-01-01 Studio has the following.

- A sidebar with Keys, Lighting, Display and Device. **Open...** and **Save as...** sit below and cover profiles.
- One dark theme with neutral surfaces, grouped cards and a single blue accent. The owner prefers the dark look.
- One main action per page, layer pickers, and centred panels for confirmations and failures.
- Readable key names, with the exact Vial name shown for the selected key.
- Unsaved parts listed in the sidebar, and a question before closing or opening a file.
- A light blue outline on the control with keyboard focus, and text contrast of at least 4.5 to 1 on windows, cards and buttons.
- Drawing directly on the canvas, instead of the photo import described below.

Still open are a full keyboard-only task, a check at real 200% scaling, light and high contrast themes, key search, and dragging to select several keys. An Actions page is not planned while macros and similar features are unused.

## A quiet workspace built around the keyboard

Use Apple’s emphasis on hierarchy, direct manipulation and immediate feedback. Respect Windows conventions for window controls, keyboard shortcuts, focus and scaling.

Open on the connected keyboard. Give the staggered layout most of the window. Keep a compact sidebar for Keys, Lighting, Display, Actions and Profiles. Put device settings and diagnostics at the bottom. Show a contextual inspector only when there is something to edit.

The header shows the device, active profile and connection state. A pending change reveals Undo, Revert and Save to keyboard. Confirm success after reading back the change. Keep previews distinct from saved values.

## Three prototype tasks

Use labelled sample data offline. On hardware, distinguish local previews from verified device changes. Hide unsupported writes and explain firmware requirements.

### Colour the navigation keys

Open Lighting and select a layer by name. Drag over the arrow cluster or Ctrl-click individual keys. The inspector reads “4 keys selected”. Pick a swatch and see the board update. Switch between “This layer” and “All layers” explicitly. Show inherited colours and offer “Use base colour”. Keep underglow separate.

### Personalize the screen

Open Display. Show the installed screen in its actual orientation alongside a larger preview. Choose a photo, crop it and place a layer label. Show the device-sized result before saving. Explain any image conversion or capacity limit beside the affected control.

### Change a thumb key

Open Keys and select the thumb key. Show its current action in plain language, such as “Hold for Layer 1”. Search for “Backspace” or press a key to assign it. Warn if the edit removes the last route to a layer. Keep raw keycodes in Advanced.

## Visual and interaction rules

- Use generous spacing, system typography, neutral surfaces and one accent. Reserve vivid multicolour areas for the actual lighting preview.
- Keep key labels legible against every RGB colour. Show selection with an outline and count. Support light, dark and high contrast themes.
- Keep the same physical geometry between Keys and Lighting. Use search and progressive disclosure instead of a permanent wall of keycodes.
- Support keyboard-only selection and editing, visible focus, screen reader labels, reduced motion and 200% scaling. Test at narrow widths with a collapsible inspector.
- When unplugged, keep the draft and show “Keyboard disconnected. Your edits are still here.” Recheck device identity and compare changes before saving after reconnect.
- A failed save keeps edits visible. Explain what was verified, what remains unsaved and how to retry.

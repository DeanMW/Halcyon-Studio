# Recovery guide

[Home](../README.md) · [Firmware](../firmware/README.md) · [Context](context.md)

Start at the top and stop as soon as the keyboard works. Only the last two sections change firmware.

## Keep these somewhere safe

- A full Vial export and a recent Studio project, with a copy on another drive.
- The [vendor recovery files](../firmware/README.md#vendor-recovery) and the [installed Studio images](../firmware/README.md#installed-builds).

## Something looks wrong

| Problem | Try |
| --- | --- |
| Studio cannot find the keyboard | Connect USB to the **left** half, close Vial, then open **Device** and choose **Refresh devices** |
| One half is dark or Studio says the other half did not answer | Unplug USB, wait five seconds and reconnect it on the left |
| Keys are wrong | **Open...** your project or Vial backup, go to **Keys** and choose **Save to keyboard** |
| Lighting or the drawing is wrong | **Open...** your project, then **Save to keyboard** on that page |
| The keyboard is waiting for 5 and 6 | Hold both keys until the countdown ends, or unplug USB |
| Studio does not start | Run **Install** from the package again. Saved files and the keyboard are not affected |

## Reinstall the Studio firmware

Follow [Update the left half](../firmware/README.md#update-the-left-half) with the installed image. The images are on the owner's PC only and are not in this repository.

## Return to the vendor firmware

Follow [Vendor recovery](../firmware/README.md#vendor-recovery). This has not been rehearsed on the owner's keyboard yet.

Expect to lose custom lighting, the startup drawing and possibly all key bindings on the keyboard. The vendor firmware uses a different matrix shape, so check any backup against it before restoring.

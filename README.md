# KADE pinball profiles for Meta Quest 3

Both the separate KADE Loader profiles and the combined dual-mode firmware worked in all three games on Meta Quest 3. The test cabinet has nine buttons and a KADE miniArcade (ATmega32U2) connected directly to the headset through a USB OTG adapter.

- **[Dual-mode firmware](https://github.com/eviltester/kade-quest-pinball-profiles/tree/a07a09d9b89d97e83a0db50baf8f1532947506d9/firmware/dual-mode)** combines both mappings in one HEX. Use **keyboard** mode for Pinball FX VR and **gamepad** mode for Pinball FX Classic VR and Star Wars Pinball VR. At the Quest home screen, hold **Pause alone for three seconds** to switch modes without reflashing.
- **[Separate KADE Loader profiles](#choose-a-profile)** let you install one mapping at a time using the XML files below.

## KADE Loader for Windows

The [KADE project on GitHub](https://github.com/kadevice/KADE) hosts the [KADE Loader source code](https://github.com/kadevice/KADE/tree/master/open%20software/loader/sources) and the [Windows installer archive for version 1.1.1.0](https://github.com/kadevice/KADE/blob/master/open%20software/loader/windows%20binaries/archive/setup_v1_1_1_0.zip) used for this setup.

If Windows detects the ATmega32U2 in programming mode but KADE Loader cannot find it, see [Fixing the USB programming driver on Windows 11](Windows-USB-driver.md).

## Choose a profile

| Game tested on Quest 3 | KADE Loader firmware | Mapping |
| --- | --- | --- |
| Pinball FX VR | USB/HID Keyboard Encoder (Custom) | [Keyboard XML](FX-VR-Power-Up-Shift-keyboard.xml) |
| Pinball FX Classic VR | USB/HID Joystick Encoder (Custom) | [Gamepad XML](Quest-Power-Up-Shift-test.xml) |
| Star Wars Pinball VR | USB/HID Joystick Encoder (Custom) | [Gamepad XML](Quest-Power-Up-Shift-test.xml) |

**Classic VR and Star Wars share one tested gamepad profile.** You can switch between them without reprogramming the KADE. With these separate profiles, load the keyboard firmware and mapping for Pinball FX VR.

In **Star Wars Pinball VR**, set the flippers to **LB/RB**, then hold **Power Up** and tap **Pause** to send **B** and save the change. See the [Star Wars setup notes](Star-Wars-Pinball-VR.md).

## Load a mapping

1. Select **KADE miniArcade (atmega32u2)** and the matching firmware from the table.
2. Choose **Customise → Import**, open the XML, then select **Save**.
3. With the KADE connected to the PC, hold **RESET**, hold **HWB**, release **RESET**, then release **HWB**.
4. Choose **Actions → Verify Device**. If verification fails, check the [USB driver](Windows-USB-driver.md) before programming.
5. Choose **Program KADE with Selected Firmware**. Wait for success before reconnecting the KADE to the headset.

If the loader rejects an XML file as invalid for the selected system, check the firmware column above. The firmware identifier in the XML must match the selected encoder.

## Power Up and Shift

Both tested profiles use the cabinet's **Power Up** button wired to **HWB**. Hold it for Shift or double-tap it to toggle Shift Lock. Shift changes button assignments within the active firmware.

The [original keyboard mapping](Saved-keyboard.xml) is a backup from before the Power Up wire moved from **B4** to **HWB**.

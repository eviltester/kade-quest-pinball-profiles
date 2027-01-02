# A custom pinball controller for Meta Quest 3

I built this wooden controller to play virtual pinball on my Meta Quest 3 with real arcade buttons. With the headset on, I can find the flipper buttons by feel, launch the ball and nudge the table in four directions. I also use **Pause** to switch modes and **Power Up** as a Shift button for menu controls.

I wired all nine buttons to a **KADE miniArcade USB encoder** (ATmega32U2). It sends each button press to the headset as keyboard or gamepad input. A USB OTG adapter connects the controller directly to the Quest 3, so I can play without a PC or a powered USB hub.

| Finished controller | Inside the cabinet |
| :---: | :---: |
| [![Wooden controller with blue arcade buttons, green labels and a USB cable](docs/images/quest-3-pinball-controller.jpg)](docs/images/quest-3-pinball-controller.jpg) | [![Open cabinet showing the nine button switches and their wiring to the KADE USB encoder](docs/images/quest-3-pinball-wiring.jpg)](docs/images/quest-3-pinball-wiring.jpg) |

Two buttons sit on the hinged lid, two on each side and three along the edge by the hinges. In the open cabinet, follow the USB cable to the red KADE board just right of centre.

When I play pinball, I put the controller on top of a [Duronic projector stand](https://www.amazon.co.uk/dp/B0C5RZCZV2) and adjust the stand to bring the flipper buttons to a comfortable height.

## About the KADE board

The [original KADE Kickstarter campaign](https://www.kickstarter.com/projects/kadevice/kade-connects-arcade-controls-to-computers-and-con) ran in late 2012. The campaign page was last updated in January 2015. You can sometimes find KADE boards second-hand. The [KADE software is open source](https://github.com/kadevice/KADE).

## Firmware and button mappings

This repository contains the firmware and button mappings I use in the controller. I tested both options below in all three games on Quest 3.

- **[Dual-mode firmware](https://github.com/eviltester/kade-quest-pinball-profiles/tree/55744f19528157bd7d399b2cba96baf143111dce/firmware/dual-mode)** combines both mappings in one HEX. Use **keyboard** mode for Pinball FX VR and **gamepad** mode for Pinball FX Classic VR and Star Wars Pinball VR. At the Quest home screen, hold **Pause alone for three seconds** to switch modes without reflashing.
- **[Separate KADE Loader profiles](#choose-a-profile)** let you install one mapping at a time using the XML files below.

## Button layout and mappings

The diagram shows the cabinet from the player's position. On each side, the flipper button is nearer to you and the nudge button is farther back. From left to right, the front buttons are **Shift**, **Pause** and **Launch**.

![Player's view of the cabinet. Nudge up is on the left of the lid and Nudge down on the right. The side nudges sit behind the flippers. Shift, Pause and Launch are on the front.](docs/images/button-layout.svg)

### Power Up and Shift

I called the front-left button **Power Up** because the early [keyboard controls for Pinball FX on Quest](https://pinball-docs.clevelandsoftwaredesign.com/docs/PinOne/Bluetooth/meta-quest/#keyboard-mapping-for-pinball-fx) listed a Power Up action on the `5` key. I originally wired that button to **B4** to send `5`. I've kept the [original keyboard mapping](Saved-keyboard.xml) as a backup.

I moved the wire from **B4** to **HWB** so the same button could act as **Shift** in both modes. Hold it while pressing another button to use the **With Shift** column, or double-tap it to toggle Shift Lock. In keyboard mode, **Shift + Launch** still sends `5`.

### Keyboard mode

Use this mapping for **Pinball FX VR**.

| Position | Button | Normal key | With Shift |
| --- | --- | --- | --- |
| Left side, near | Left flipper | `U` | `U` |
| Left side, far | Nudge left | `F` | `F` |
| Right side, near | Right flipper | `6` | `6` |
| Right side, far | Nudge right | `D` | `D` |
| Front left | Shift (Power Up) | Modifier | — |
| Front centre | Pause | `I` | `I` |
| Front right | Launch | `8` | `5` |
| Top left | Nudge up | `A` | `A` |
| Top right | Nudge down | `S` | `S` |

### Gamepad mode

Use this mapping for **Pinball FX Classic VR** and **Star Wars Pinball VR**.

| Position | Button | Normal input | With Shift |
| --- | --- | --- | --- |
| Left side, near | Left flipper | LB | Right stick left |
| Left side, far | Nudge left | Left stick left | D-pad left |
| Right side, near | Right flipper | RB | Right stick right |
| Right side, far | Nudge right | Left stick right | D-pad right |
| Front left | Shift (Power Up) | Modifier | — |
| Front centre | Pause | Start | B / Back |
| Front right | Launch | A | X |
| Top left | Nudge up | Left stick up | D-pad up |
| Top right | Nudge down | Left stick down | D-pad down |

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

## Similar projects

If you're building a controller from scratch, take a look at CosmicMac's [ESP32 VR Pinball Controller](https://github.com/CosmicMac/ESP32-VR-Pinball-Controller). It uses a more modern ESP32-S3 development board that should be easier to get hold of than a second-hand KADE. It connects over Bluetooth and uses an MPU6050 sensor to detect physical nudges.

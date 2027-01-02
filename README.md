# A custom pinball controller for Meta Quest 3

I built this wooden controller to play virtual pinball on my Meta Quest 3 with real arcade buttons. With the headset on, I can find the flipper buttons by feel, launch the ball and nudge the table in four directions. I also use **Pause** to switch modes and **Power Up** as a Shift button for menu controls.

I wired all nine buttons to a **KADE miniArcade USB encoder** (ATmega32U2). It sends each button press to the headset as keyboard or gamepad input. A USB OTG adapter connects the controller directly to the Quest 3, so I can play without a PC or a powered USB hub.

[Firmware](#firmware-and-button-mappings) · [Button layout](#button-layout-and-mappings) · [Pinball FX VR](#pinball-fx-vr) · [Pinball FX Classic VR](#pinball-fx-classic-vr) · [Star Wars Pinball VR](#star-wars-pinball-vr)

| Finished controller | Inside the cabinet |
| :---: | :---: |
| [![Wooden controller with blue arcade buttons, green labels and a USB cable](docs/images/quest-3-pinball-controller.jpg)](docs/images/quest-3-pinball-controller.jpg) | [![Open cabinet showing the nine button switches and their wiring to the KADE USB encoder](docs/images/quest-3-pinball-wiring.jpg)](docs/images/quest-3-pinball-wiring.jpg) |

Two buttons sit on the hinged lid, two on each side and three along the edge by the hinges. In the open cabinet, follow the USB cable to the red KADE board just right of centre.

When I play pinball, I put the controller on top of a [Duronic projector stand](https://www.amazon.co.uk/dp/B0C5RZCZV2) and adjust the stand to bring the flipper buttons to a comfortable height.

## About the KADE board

The [original KADE Kickstarter campaign](https://www.kickstarter.com/projects/kadevice/kade-connects-arcade-controls-to-computers-and-con) ran in late 2012. The campaign page was last updated in January 2015. You can sometimes find KADE boards second-hand. The [KADE software is open source](https://github.com/kadevice/KADE).

## Firmware and button mappings

**[Download the dual-mode firmware](https://github.com/eviltester/kade-quest-pinball-profiles/raw/refs/heads/main/firmware/dual-mode/kade-quest-dual-atmega32u2.hex)** · [Installation and testing](firmware/dual-mode/README.md) · [Original KADE Loader profiles](#choose-a-profile)

This is the firmware I use on my **16 MHz KADE miniArcade with an ATmega32U2**. I tested all three games and switched between keyboard and gamepad modes on my Quest 3. One HEX contains both modes.

| Game and controls | Required mode | Quick tip |
| --- | --- | --- |
| [Pinball FX VR](#pinball-fx-vr) | Keyboard | Shift + Launch sends the Power Up key. |
| [Pinball FX Classic VR](#pinball-fx-classic-vr) | Gamepad | Hold Shift and tap a flipper to change tables. |
| [Star Wars Pinball VR](#star-wars-pinball-vr) | Gamepad | Set the flippers to LB/RB and use Shift + Pause to save and back out. |

**To switch modes**, close the game and return to the Quest home screen. With Shift Lock off and all other buttons released, hold **Pause alone for three seconds**, then release it. Wait for the KADE to reconnect before opening the game. It remembers your choice when unplugged. A short tap of Pause pauses the game.

## Button layout and mappings

The diagram shows the cabinet from the player's position. On each side, the flipper button is nearer to you and the nudge button is farther back. From left to right, the front buttons are **Shift**, **Pause** and **Launch**.

![Player's view of the cabinet. Nudge up is on the left of the lid and Nudge down on the right. The side nudges sit behind the flippers. Shift, Pause and Launch are on the front.](docs/images/button-layout.svg)

### Power Up and Shift

I called the front-left button **Power Up** because the early [keyboard controls for Pinball FX on Quest](https://pinball-docs.clevelandsoftwaredesign.com/docs/PinOne/Bluetooth/meta-quest/#keyboard-mapping-for-pinball-fx) listed a Power Up action on the `5` key. I originally wired that button to **B4** to send `5`. I've kept the [original keyboard mapping](Saved-keyboard.xml) as a backup.

I moved that wire from **B4** to **HWB** so Power Up could act as **Shift** in both modes. The KADE handles Shift inside the controller.

- **Hold Shift** before pressing the other button. For a flipper, the firmware keeps the action you chose until you release that flipper.
- **Double-tap Shift** with all other buttons released to turn Shift Lock on or off. In gamepad mode the flippers then send right-stick left and right. The nudges, Launch and Pause use their shifted inputs.
- **If Pause won't switch modes**, reconnect the KADE with all buttons released. That clears Shift Lock and keeps the saved mode.

## Pinball FX VR

**Use keyboard mode.** Launch is the only button whose key changes with Shift. Hold Shift and press Launch to send the Power Up key on tables that support it.

| Cabinet button | Normal action and key | With Shift |
| --- | --- | --- |
| Left flipper | Flip left · `U` | Same |
| Right flipper | Flip right · `6` | Same |
| Nudge left | Nudge left · `F` | Same |
| Nudge right | Nudge right · `D` | Same |
| Nudge up | Nudge up · `A` | Same |
| Nudge down | Nudge down · `S` | Same |
| Launch | Launch the ball · `8` | Power Up · `5` |
| Pause | Tap to pause · `I` | Pause · `I` |
| Shift | Double-tap to toggle Shift Lock | Hold with Launch for Power Up |

## Pinball FX Classic VR

**Use gamepad mode.** Connect the KADE before opening Classic and press **Launch (A)** first. At the **LT/RT** table selector, leave Shift Lock off. Hold Shift, tap the left or right flipper, then release Shift before playing.

| Cabinet button | Normal action and input | With Shift held |
| --- | --- | --- |
| Left flipper | Flip left · LB | Previous table |
| Right flipper | Flip right · RB | Next table |
| Nudge left | Nudge left · left stick left | D-pad left |
| Nudge right | Nudge right · left stick right | D-pad right |
| Nudge up | Nudge up · left stick up | D-pad up |
| Nudge down | Nudge down · left stick down | D-pad down |
| Launch | Confirm a selection or launch the ball · A | X when prompted |
| Pause | Tap to open the pause menu · Start | Back · B |
| Shift | Double-tap to toggle Shift Lock | Hold for table selection or menu controls |

Use the D-pad for menu navigation. When Classic initially ignored the table controls on my Quest 3, I restarted the headset and tried again. Both directions then worked. The [firmware guide](firmware/dual-mode/README.md#gamepad-flippers) explains the two axes behind the LT/RT prompts.

## Star Wars Pinball VR

**Use gamepad mode.** Connect the KADE before opening the game and press **Launch (A)** first. In the Fan Cave, walk towards the TV on the left. Open **Options → Controls** and set **Flipper Controls** to **LB/RB**. Hold **Shift** and tap **Pause** to send **B** and save as you back out. I lost the setting when I left the menu another way.

| Cabinet button | Normal action and input | Menu or camera control |
| --- | --- | --- |
| Left flipper | Flip left · LB | Shift Lock on, Shift released → right stick left |
| Right flipper | Flip right · RB | Shift Lock on, Shift released → right stick right |
| Nudge left | Move or nudge left · left stick left | Shift + nudge → D-pad left |
| Nudge right | Move or nudge right · left stick right | Shift + nudge → D-pad right |
| Nudge up | Walk forwards or nudge up · left stick up | Shift + nudge → D-pad up |
| Nudge down | Walk backwards or nudge down · left stick down | Shift + nudge → D-pad down |
| Launch | Confirm a selection or launch the ball · A | Shift + Launch → X when prompted |
| Pause | Tap to pause · Start | Shift + Pause → B / Back |
| Shift | Hold for menu controls | Double-tap to toggle Shift Lock |

**To try turning in the Fan Cave**, double-tap Shift, let go and tap either flipper. Double-tap Shift again to walk or play. Holding Shift uses Classic's table-selection inputs in both games. I've checked the left/right stick signals in the firmware, but I haven't confirmed camera turning in the Fan Cave with this build. See the [Star Wars setup notes](Star-Wars-Pinball-VR.md).

## KADE Loader for Windows

The [KADE project on GitHub](https://github.com/kadevice/KADE) hosts the [KADE Loader source code](https://github.com/kadevice/KADE/tree/master/open%20software/loader/sources) and the [Windows installer archive for version 1.1.1.0](https://github.com/kadevice/KADE/blob/master/open%20software/loader/windows%20binaries/archive/setup_v1_1_1_0.zip) used for this setup.

If Windows detects the ATmega32U2 in programming mode but KADE Loader cannot find it, see [Fixing the USB programming driver on Windows 11](Windows-USB-driver.md).

## Choose a profile

These XML files are an alternative to the dual-mode HEX. Use them to install one mode at a time with KADE Loader. The gamepad XML sends right-stick left/right with Shift held. Use the [dual-mode firmware](firmware/dual-mode/README.md) for Classic's two-way table selection and the three-second Pause switch.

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

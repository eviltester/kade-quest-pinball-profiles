# Star Wars Pinball VR on Meta Quest 3

**To save the flipper setting, hold Power Up and tap Pause.** This sends gamepad **B** to back out of the controls menu. On this cabinet, leaving the menu another way lost the change.

I use the [dual-mode firmware](firmware/dual-mode/README.md) in **gamepad mode** with the KADE miniArcade connected directly to the Quest 3 over USB OTG. The front-left Power Up button is wired to **HWB** for Shift.

## Set up the flippers

1. Connect the KADE before opening the game. Press **A / Launch** on the cabinet first at the main menu.
2. In the Fan Cave, use the nudge buttons to move towards the TV on the left. If you need to turn, try the Shift Lock controls below.
3. Open **Options → Controls** and set **Flipper Controls** to **LB/RB** (bumpers).
4. With Shift Lock off, hold **Power Up**, tap and release **Pause**, then release **Power Up**. This backs out with **B** and saves the setting.
5. Reopen Controls to check that **LB/RB** is still selected. Back out with **B** again and test both flippers at a table.

## Moving around the Fan Cave

With Shift Lock off, the nudge buttons move the left stick. To try turning, double-tap **Power Up**, let go, then tap the left or right flipper. This sends right-stick left or right. Double-tap **Power Up** again to return to walking and normal flippers.

The [Quest controller guide from Xgaming](https://support.xgaming.com/support/solutions/articles/12000107466-important-using-x-arcade-with-star-wars-pinball-vr-pinball-vr-classics-quest-) describes how the game uses the sticks for movement and camera control. I verified the KADE's right-stick signals in simulation. I still need to confirm turning in the Fan Cave with this build.

**Holding Power Up** with Shift Lock off sends the [Classic table selection inputs](firmware/dual-mode/README.md#gamepad-flippers) on the flippers. For all nine buttons, see the [Star Wars control table](README.md#star-wars-pinball-vr).

## If you use the separate gamepad XML

The [gamepad profile](Quest-Power-Up-Shift-test.xml) uses **USB/HID Joystick Encoder (Custom)** in KADE Loader. On that profile, **hold Power Up** and tap a flipper to send right-stick left or right. The LB/RB setting and the B button save procedure are the same.

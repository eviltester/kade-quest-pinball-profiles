# Dual-mode firmware for the KADE miniArcade

[Download the application HEX](kade-quest-dual-atmega32u2.hex) for the **16 MHz Minimus AVR USB 32K with an ATmega32U2**. This build combines the keyboard and gamepad mappings for my [nine-button Quest 3 pinball controller](../../README.md). The original [keyboard](../../FX-VR-Power-Up-Shift-keyboard.xml) and [gamepad](../../Quest-Power-Up-Shift-test.xml) profiles remain available for recovery.

**Tested in all three games on Meta Quest 3.** With this HEX installed on the nine-button KADE cabinet, Pinball FX VR worked in **keyboard** mode. Pinball FX Classic VR and Star Wars Pinball VR both worked in **gamepad** mode.

**Windows 11 checks.** After flashing this HEX, Windows detected the gamepad. Holding Pause alone for three seconds switched the same board to a keyboard. The A / Launch test below produced `8`, `5`, `8`. The combined firmware also passed the control tests and AVR CPU simulation.

## Select a mode

Plug in normally. The first start with no saved preference uses **gamepad**. To change modes, close the game, turn off Shift Lock, release every other button and **hold Pause alone for three seconds**. Release it and wait for the host to recognise the controller again. The firmware sends a neutral report, detaches for about 650 ms and reconnects in the other mode. It remembers the choice across power cycles.

| Mode | Games | Windows USB ID | Quick check |
| --- | --- | --- | --- |
| Gamepad | Pinball FX Classic VR and Star Wars Pinball VR | `10C4:82C0` | In Game Controllers, pressing the flippers lights buttons 7 and 8 |
| Keyboard | Pinball FX VR | `16C0:047E` | In Notepad, A, Power Up + A, then A types `858` |

A short Pause press sends Start (gamepad) or I (keyboard) on **release**. A long press switches once without sending Pause. Holding any other button during the gesture prevents a switch. The firmware leaves the LED pins as inputs, so the LEDs do not indicate mode.

| Cabinet button | Gamepad | Gamepad with Power Up | Keyboard | Keyboard with Power Up |
| --- | --- | --- | --- | --- |
| Flippers | LB / RB | Right stick left / right | U / 6 | U / 6 |
| A / Launch | A | X | 8 | 5 |
| Pause | Start | B / Back | I | I |
| Nudges up / down / left / right | Left stick | D-pad | A / S / F / D | A / S / F / D |

Power Up remains wired to **HWB**. Hold it for Shift or double-tap it to toggle Shift Lock. A tap used with another button does not count towards the double-tap. In [Star Wars](../../Star-Wars-Pinball-VR.md), choose **LB/RB**, then hold Power Up and tap Pause to save and back out.

## Install and check on Windows

Use the [same KADE Loader and driver setup](../../README.md#kade-loader-for-windows) as for the working profiles. Installing the HEX replaces the application on the controller. Use only the ATmega32U2 version of the cabinet. Keep the original XML files available before flashing.

1. Connect the KADE to the PC. In KADE Loader 1.1.1.0 select **KADE miniArcade (atmega32u2)**.
2. Choose **File → Load HEX File…** and open `kade-quest-dual-atmega32u2.hex`. Both mappings are compiled into the image. XML import is for the stock profiles.
3. Hold RESET, hold HWB (Power Up), release RESET, then release HWB. Choose **Actions → Verify Device**. The programming device should be `03EB:2FF0`. If verification fails, stop and follow the [driver guide](../../Windows-USB-driver.md).
4. Confirm the button says **Program HEX to Device**. Click it once and wait for the success message before unplugging. Reconnect with all controls released.

## Check the cabinet before connecting to Quest

1. **Gamepad.** Press **Win + R**, enter `joy.cpl`, select the KADE, then choose **Properties → Test**. The flippers should light buttons 7 and 8. Check that the four nudges move the stick and that holding Power Up changes them to D-pad directions. Hold Power Up and tap Pause to check button 2 (Back).
2. **Switch modes.** With Shift Lock off, release every button. Hold Pause alone for three seconds, release it and wait for Windows to recognise the keyboard. The KADE will disappear from Game Controllers while in keyboard mode.
3. **Keyboard.** Open KADE Loader's Keyboard Input Tester (`C:\Program Files (x86)\KADE Loader\keytest.exe` on a default installation) or a blank Notepad window. Press A / Launch, hold Power Up and tap A / Launch, then release Power Up and press A / Launch again. Look for `8`, `5`, `8`. The flippers send `U` and `6`.
4. **Remembered mode.** Unplug the board, reconnect with all buttons released and repeat the keyboard check. Hold Pause alone for three seconds again to return to gamepad mode. Reopen `joy.cpl` to confirm the gamepad has returned.

On Quest, choose the mode at the home screen before opening a game. If the headset misses the USB reconnect, unplug and reconnect once with no buttons pressed. Try the cabinet's A button first in Classic and Star Wars.

## Return to stock

Reopen KADE Loader, select the original keyboard or joystick firmware and use **Customise → Import** with its matching [tested XML](../../README.md#choose-a-profile). Save, enter programming mode with RESET and HWB, verify, then use **Program KADE with Selected Firmware**. If Windows can't detect the dual-mode firmware, you can still restore a profile as long as the stock DFU bootloader is intact.

The HEX contains application flash only, below `0x7000`. It contains no bootloader, fuse or EEPROM image. At runtime only the final two EEPROM bytes (`0x3FE` and `0x3FF`) store the mode and validity tag. The loader may rewrite its own mapping data when flashing. Always keep the XML files.

## Build and test

Use Python 3.10+ from this directory in a full checkout. Run `python build.py --fetch` once, then `python build.py` for cached builds. The script downloads checksum-verified LUFA sources and, on Windows, the Arduino AVR GCC 7.3.0 toolchain into a temporary cache. It does not flash a device. On other systems supply avr-gcc, avr-libc and AVR binutils on PATH. Use `--cache PATH` to choose a different cache location.

- The generated file is `build/kade-quest-dual-atmega32u2.hex`. The copy beside this guide is the prebuilt image. Rebuilding leaves that copy untouched.
- `python build.py --test` also runs native control tests. Use a Visual Studio x64 Developer Prompt on Windows, or a C11 compiler on PATH.
- For the optional CPU test, install avr8js 0.21.0 and run `node tests/avr_smoke.cjs` after building, with `avr-nm` on PATH. This tests the AVR instructions, timer and persistent state with simulated pins, PLL lock and endpoint allocation. It does not simulate a USB host.
- The build checks Intel HEX record checksums and addresses, all 80 assignments, four USB strings and six descriptor fingerprints against the two tested KADE Loader 1.1.1.0 images. Changing an XML requires rebuilding to change the firmware.

The original board pin layout and USB compatibility data come from the installed KADE profiles and the [KADE miniArcade project](https://github.com/kadevice/KADE/tree/master/open%20software/firmwares/KADE%20miniArcade/sources). This independent application uses [LUFA 210130](https://github.com/abcminiuser/lufa/tree/fa2cc3e1c3abab7c971506bd86ca4e28ecc7d288). Keep the [LUFA copyright and licence](LUFA-LICENSE.txt) with the image.

# Fixing the KADE USB programming driver on Windows 11

This fix worked with a KADE miniArcade (ATmega32U2), KADE Loader 1.1.1.0 and 64-bit Windows 11. The cabinet worked as a keyboard, but the loader reported `dfu-programmer: no device present` when we tried to verify the board in programming mode.

Windows had detected the bootloader. Device Manager showed [Code 52](https://learn.microsoft.com/en-us/windows-hardware/drivers/install/cm-prob-unsigned-driver) because Windows could not verify the signature of the old driver. We upgraded the programming driver and left driver signature enforcement enabled.

## 1. Identify the board in programming mode

1. Connect the KADE to the Windows PC. In KADE Loader, select **KADE miniArcade (atmega32u2)**.
2. Hold **RESET** on the board. While holding it, press and hold **HWB**. On this cabinet, the external **Power Up** button also operates HWB.
3. Release **RESET** first, then release **HWB**.
4. Try **Actions → Verify Device** in KADE Loader. If verification succeeds, skip the driver upgrade.
5. If verification fails, open **Device Manager → ATmega32U2 → Properties**. Check **General** for Code 52 and **Details → Hardware Ids** for `USB\VID_03EB&PID_2FF0`.

| USB ID on this cabinet | Mode | What to do |
| --- | --- | --- |
| `03EB:2FF0` | ATmega32U2 DFU bootloader | Upgrade this driver for the Code 52 fault |
| `16C0:047E` | USB keyboard | Leave the driver alone and repeat the RESET/HWB sequence |
| `10C4:82C0` | USB gamepad | Leave the driver alone and repeat the RESET/HWB sequence |

## 2. Upgrade the DFU driver with Zadig

1. Leave the board connected in programming mode. Download and run [Zadig](https://zadig.akeo.ie/). We used version 2.9.
2. Choose **Options → List All Devices** and select **ATmega32U2 DFU**.
3. **Check both USB ID boxes before proceeding.** The left box must read **03EB** and the right box **2FF0**. Stop if either differs.
4. The old driver on the left was **libusb0 (v0.1.12.1)**. Use the arrows on the right to select **libusb-win32 (v1.4.0.0)**. This matches the `libusb0.dll` interface used by the copy of `dfu-programmer` bundled with this KADE Loader version.
5. Click **Upgrade Driver**, wait for the success message and close Zadig. Keep the board connected.

## 3. Verify before programming

In Device Manager, **ATmega32U2 DFU** should now report that it is working properly. On our PC, the driver provider was **libusb-win32** and the version was **1.4.0.0**.

In KADE Loader, choose **Actions → Verify Device** again. Once it succeeds, continue with the [dual-mode HEX](firmware/dual-mode/README.md#install-and-check-on-windows) or your [selected XML profile](README.md#load-a-mapping). If it still fails, check the device ID and driver status again before trying to program the board.

### Optional read-only check

On a default installation, this PowerShell command runs the same device query as the loader's verification step.

```powershell
& 'C:\Program Files (x86)\KADE Loader\programmer\dfu\dfu-programmer.exe' atmega32u2 get family
```

After the upgrade it returned `Family Code: 0x1e (30)`. This checks communication without erasing or writing firmware.

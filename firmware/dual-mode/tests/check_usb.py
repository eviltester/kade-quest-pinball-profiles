"""Independent checks on the flat AVR image. Fingerprints are from KADE Loader
1.1.1.0 (miniArcade, kade-key-custom and kade-joy-custom), not from this build.
"""
from hashlib import sha256


def check_usb(binary, maps):
    for name, size, prefix, digest in (
        ("gamepad device", 18, "12011001", "443fdf00b4b44ce97bf422c84b7d4a8344bd6b9b3703d1451fb733d105a4c03f"),
        ("gamepad config", 34, "09022200", "9a78ee3378fd9652373885fe55f9f0f96f50a583709255d2ab1069c26142149f"),
        ("gamepad report", 112, "05010905", "9cb92852962f40ceb05bcfdfad7382a557175d12dccd6b4f4c1631a117c967e5"),
        ("keyboard device", 18, "12010002", "e1c15a487d9220dc153cd55b1d3d2fbb99a0853edb4cd1ff1102940ccf0b63a2"),
        ("keyboard config", 34, "09022200", "1384ed517759bfd9f9c0481aed193cd380ae3963041618b155b6a87df24510e2"),
        ("keyboard report", 63, "05010906", "7eaaf7334d94ec9db3a55b0df21c62bd3c6a08e0957f5ca8d8946f29c6e7f6a8"),
    ):
        index = binary.find(bytes.fromhex(prefix))
        while index >= 0 and sha256(binary[index:index + size]).hexdigest() != digest:
            index = binary.find(bytes.fromhex(prefix), index + 1)
        if index < 0:
            raise ValueError(f"Mismatch in {name} descriptor")
    for name in ("KADE", "USB Keyboard Encoder", "kadevice.com", "KADE - Kick Ass Dynamic Encoder"):
        desc = bytes((2 + len(name)*2, 3)) + name.encode("utf-16le")
        if desc not in binary:
            raise ValueError(f"Missing USB string {name}")
    data = bytes(n for mode in maps for row in mode for n in row)
    if len(data) != 80 or data not in binary:
        raise ValueError("HEX does not contain all four assignment banks")
    print("PASS: 6 stock USB descriptors, 4 USB strings, 80 XML assignments in application image.")

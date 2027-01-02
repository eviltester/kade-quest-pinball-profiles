"""Build the two-mode image without opening a USB device or running a programmer."""
import argparse
import hashlib
import os
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile
import urllib.request
import xml.etree.ElementTree as ET
import zipfile

HERE = Path(__file__).resolve().parent
PROFILES = HERE.parents[1]
BUILD = HERE / "build"
LUFA = "fa2cc3e1c3abab7c971506bd86ca4e28ecc7d288"  # LUFA-210130
LUFA_HASH = "a8e23712281830e32b88ce08d8b474c9cabee396f5bafd6c9cedee3ba81839c6"
AVR_URL = ("https://downloads.arduino.cc/tools/"
           "avr-gcc-7.3.0-atmel3.6.1-arduino7-i686-w64-mingw32.zip")
AVR_HASH = "a54f64755fff4cb792a1495e5defdd789902a2a3503982e81b898299cf39800e"
IMAGE = "kade-quest-dual-atmega32u2.hex"
APP_LIMIT = 0x7000  # keep the entire upper 4096 bytes free
PINS = [f"{b}{n}" for b in "AB" for n in range(1, 11)]


def require(ok, message):
    if not ok:
        raise ValueError(message)


def unpack(cache, name, url, digest, fetch, prefix=""):
    archive = cache / (name + ".zip")
    if not archive.exists():
        if not fetch:
            raise SystemExit(f"{name} missing. Use --fetch once to download pinned dependencies.")
        cache.mkdir(parents=True, exist_ok=True)
        print("Fetching", url, flush=True)
        with urllib.request.urlopen(url, timeout=90) as src:
            data = src.read()
        require(hashlib.sha256(data).hexdigest() == digest, f"Unexpected {name} archive")
        archive.write_bytes(data)
    require(hashlib.sha256(archive.read_bytes()).hexdigest() == digest, f"Invalid {archive}")
    target = cache / (name + "-" + digest[:12])
    if not (target / ".complete").is_file():
        with zipfile.ZipFile(archive) as z:
            z.extractall(target, [n for n in z.namelist() if n.startswith(prefix)])
        (target / ".complete").touch()
    return target


def load_map(filename, firmware, supported):
    root = ET.parse(PROFILES / filename).getroot()
    require(root.tag == "KADE-XML" and root.get("firmware") == firmware, filename)
    result = []
    for bank in ("NORMAL", "SHIFTED"):
        elements = root.find("MAPPINGS/" + bank)
        require(elements is not None and sorted(n.tag for n in elements) == sorted(PINS),
                f"Missing or duplicate pins in {filename} {bank}")
        values = [int(elements.findtext(pin)) for pin in PINS]
        require(set(values) <= supported, f"Unsupported action in {filename} {bank}")
        result.append(values)
    return result


def generate_maps():
    joy = load_map("Quest-Power-Up-Shift-test.xml", "kade-joy-custom",
                   set(range(22)) | {31, 32, 33, 34})
    key = load_map("FX-VR-Power-Up-Shift-keyboard.xml", "kade-key-custom", set(range(37)))
    lines = ["static const uint8_t maps[2][2][PIN_COUNT] MAP_STORAGE = {"]
    for mode in (joy, key):
        lines.append("    {")
        for row in mode:
            lines.append("        {" + ", ".join(map(str, row)) + "},")
        lines.append("    },")
    (BUILD / "maps.h").write_text("\n".join(lines + ["};", ""]), encoding="ascii")
    return joy, key


def run(*args):
    subprocess.run([str(a) for a in args], cwd=HERE, check=True)


def native_tests():
    program = BUILD / ("controls-test.exe" if os.name == "nt" else "controls-test")
    if os.name == "nt" and shutil.which("cl"):
        run("cl", "/nologo", "/std:c11", "/O2", "/W4", "/WX", "/Ibuild", "/I.",
            "/Fobuild\\", "/Fe" + str(program), "controls.c", "tests/controls_test.c")
    else:
        cc = os.environ.get("CC", "cc")
        if not shutil.which(cc):
            raise SystemExit("For --test use a C11 compiler or Visual Studio Developer Prompt.")
        run(cc, "-std=c11", "-O2", "-Wall", "-Wextra", "-Werror", "-Ibuild", "-I.",
            "controls.c", "tests/controls_test.c", "-o", program)
    run(program)


def check_image(path):
    # avr-objcopy emits only 16-bit data records and EOF for this target.
    binary = bytearray()
    done = False
    for line in path.read_text(encoding="ascii").splitlines():
        require(not done and line.startswith(":"), "Invalid HEX record")
        row = bytes.fromhex(line[1:])
        require(len(row) == row[0] + 5 and sum(row) % 256 == 0, "Bad HEX length or checksum")
        if row[3] == 1:
            require(row == bytes.fromhex("00000001ff"), "Bad EOF record")
            done = True
        else:
            require(row[3] == 0 and int.from_bytes(row[1:3], "big") == len(binary),
                    "Unexpected record type, gap or address")
            binary += row[4:-1]
    require(done and 0 < len(binary) <= APP_LIMIT, "Empty file or bootloader overlap")
    return bytes(binary)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--fetch", action="store_true", help="fetch missing pinned tools")
    parser.add_argument("--test", action="store_true", help="also run native C tests")
    parser.add_argument("--cache", type=Path, default=Path(tempfile.gettempdir()) / "kade-dual-build-v1")
    args = parser.parse_args()
    BUILD.mkdir(exist_ok=True)
    maps = generate_maps()
    require([[row[PINS.index(p)] for p in ("A10", "B10")] for row in maps[0]]
            == [[11, 12], [33, 34]], "The cabinet uses A10 and B10 for its flippers")
    if args.test:
        native_tests()

    cache = args.cache.resolve()
    root = unpack(cache, "lufa", "https://codeload.github.com/abcminiuser/lufa/zip/" + LUFA,
                  LUFA_HASH, args.fetch, "lufa-" + LUFA + "/LUFA/") / ("lufa-" + LUFA)
    core = root / "LUFA/Drivers/USB/Core"
    if os.name == "nt":
        tools = unpack(cache, "avr", AVR_URL, AVR_HASH, args.fetch) / "avr/bin"
        os.environ["PATH"] = str(tools) + os.pathsep + os.environ["PATH"]
    sources = [core / (s + ".c") for s in
               ("ConfigDescriptors", "DeviceStandardReq", "Events", "USBTask")]
    sources += [core / "AVR8" / (s + "_AVR8.c") for s in
                ("Device", "Endpoint", "EndpointStream", "USBController", "USBInterrupt")]
    flags = ["-mmcu=atmega32u2", "-DF_CPU=16000000UL", "-DF_USB=16000000UL",
             "-DARCH=ARCH_AVR8", "-DBOARD=BOARD_NONE", "-DUSE_LUFA_CONFIG_HEADER",
             "-I.", "-Ibuild", "-I" + str(root), "-std=gnu11", "-Os", "-Wall", "-Wextra",
             "-ffunction-sections", "-fdata-sections", "-fno-strict-aliasing"]
    elf = BUILD / "dual.elf"
    objects = []
    for source in [Path("main.c"), Path("controls.c"), Path("usb.c")] + sources:
        obj = BUILD / (source.stem + ".o")
        checks = [] if source in sources else ["-Werror"]
        run("avr-gcc", *flags, *checks, "-c", source, "-o", obj)
        objects.append(obj)
    run("avr-gcc", "-mmcu=atmega32u2", *objects,
        "-Wl,--gc-sections,-Map,build/dual.map", "-o", elf)
    run("avr-size", "--format=avr", "--mcu=atmega32u2", elf)
    run("avr-objcopy", "-O", "ihex", "-j", ".text", "-j", ".data", elf, BUILD / IMAGE)
    binary = check_image(BUILD / IMAGE)
    sys.path.insert(0, str(HERE / "tests"))
    from check_usb import check_usb
    check_usb(binary, maps)
    dest = BUILD / IMAGE
    print(f"Verified {len(binary)} application bytes. SHA-256 {hashlib.sha256(dest.read_bytes()).hexdigest()}")
    print(dest)


if __name__ == "__main__":
    main()

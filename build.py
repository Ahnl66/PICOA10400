"""Build the Atari 2600 PAL menu and the RP2040 firmware together."""
from pathlib import Path
import argparse
import os
import shutil
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parent
BUILD = ROOT / "Build"
BOARD = ("rp2040:rp2040:generic:flash=16777216_15728640,freq=250,"
         "usbstack=tinyusb,boot2=boot2_w25q080_2_padded_checksum")
SOURCES = {
    "PicoA10400": ("aotta/PicoA10400", "e9800a4eba37b05d21136bec879b2139ca1a6f24"),
    "SdFat": ("adafruit/SdFat", "20f3ffa005c1db4e8184735329afbf7e5c90a66a"),
    "Adafruit_SPIFlash": ("adafruit/Adafruit_SPIFlash", "51e92985b831c13aaabc98e71f111fa7298edc0d"),
}


def checkout(cache, name):
    repo, revision = SOURCES[name]
    path = cache / name
    if not path.exists():
        subprocess.run(["git", "clone", "--no-checkout", f"https://github.com/{repo}.git", path], check=True)
        subprocess.run(["git", "-C", path, "checkout", revision], check=True)
    actual = subprocess.check_output(["git", "-C", path, "rev-parse", "HEAD"], text=True)
    if actual.strip() != revision:
        raise ValueError(f"Expected {name} revision {revision}")
    return path


def build(cache, work, mads):
    assembly = "PicoText.asm"
    BUILD.mkdir(exist_ok=True)
    rom = work / "raster.bin"
    subprocess.run([mads, assembly, "-i:.", f"-o:{rom}"], cwd=ROOT / "Source", check=True)
    data = rom.read_bytes()
    if len(data) != 4096:
        raise ValueError("Expected a 4 KiB menu")
    upstream = checkout(cache, "PicoA10400")
    sketch = work / "PicoA10400"
    sketch.mkdir()
    for name in ("PicoA10400.ino", "supercharger_bios.h"):
        (sketch / name).write_bytes(subprocess.check_output(
            ["git", "-C", upstream, "show", f"HEAD:PicoA10400/{name}"]))
    subprocess.run(["git", "apply", "--whitespace=nowarn", ROOT / "Firmware/menu_raster.patch"],
                   cwd=work, check=True)
    shutil.copy(ROOT / "Firmware/menu_raster.h", sketch)
    shutil.copy(rom, BUILD / "menu.bin")
    subprocess.run(["git", "apply", "--whitespace=nowarn", ROOT / "Firmware/folders.patch"],
                   cwd=work, check=True)
    rows = [", ".join(f"0x{value:02x}" for value in data[i:i+16]) for i in range(0, 4096, 16)]
    (sketch / "rom.h").write_text("uint8_t rom_table[144*1024] = {\n" + ",\n".join(rows) + "\n};\n")
    cli = shutil.which("arduino-cli") or "/Applications/Arduino IDE.app/Contents/Resources/app/lib/backend/resources/arduino-cli"
    subprocess.run([cli, "compile", "--fqbn", BOARD, "--library", checkout(cache, "SdFat"),
                    "--library", checkout(cache, "Adafruit_SPIFlash"),
                    "--build-path", work / "out", sketch], check=True)
    uf2 = (work / "out/PicoA10400.ino.uf2").read_bytes()
    payload = b"".join(uf2[i+32:i+288] for i in range(0, len(uf2), 512))
    if payload.count(data) != 1:
        raise ValueError("Embedded Atari ROM verification failed")
    output = BUILD / "PicoA10400-RP2040-PAL-AHNL66.uf2"
    output.write_bytes(uf2)
    print(output)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--cache", type=Path, default=Path.home() / ".cache/picoa10400")
    parser.add_argument("--mads", default=os.environ.get("MADS", "mads"))
    args = parser.parse_args()
    args.cache.mkdir(parents=True, exist_ok=True)
    assembler = shutil.which(args.mads)
    if not assembler:
        parser.error("Install MADS or specify --mads /path/to/mads")
    with tempfile.TemporaryDirectory() as directory:
        build(args.cache.resolve(), Path(directory), str(Path(assembler).resolve()))

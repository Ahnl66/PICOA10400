# Building the PAL firmware

The reference build used macOS on Apple silicon, Python 3.11, MADS 2.1.7, Arduino CLI 1.5.1 and Arduino-Pico 5.6.0. No Python packages are needed.

## Tool setup

Follow the [README](../README.md#build) to install the board core. If Arduino IDE is installed on macOS, its bundled CLI can be used from the terminal.

```sh
export PATH="/Applications/Arduino IDE.app/Contents/Resources/app/lib/backend/resources:$PATH"
arduino-cli version
arduino-cli core list
```

Use the MADS executable for your host platform. If it is outside PATH, pass its location explicitly.

```sh
python3 build.py --mads /absolute/path/to/mads
```

The environment variable `MADS` also accepts an executable path. The build looks for the Arduino CLI on PATH and then in the standard macOS Arduino IDE bundle.

## Build inputs and outputs

1. MADS assembles `Source/PicoText.asm` with the register definitions and timing macros in the same directory. It imports fixed byte ranges from `Source/pal-base.bin`, the preserved 4 KiB PAL menu from the earlier alignment work. Those portions currently require this binary input. Its SHA-256 is `dfa484c8d6effc69d344423d34d27978302ea2beedc9b10dd7c1fd1fb9d81c1b`.
2. The script checks out PicoA10400, SdFat and Adafruit_SPIFlash at the exact commits in [build.py](../build.py). The default cache is `~/.cache/picoa10400`. Choose a different directory with `--cache PATH`.
3. In a temporary directory, the script extracts the upstream sketch and Supercharger BIOS, applies `menu_raster.patch` followed by `folders.patch`, and installs `menu_raster.h`. The original CRLF patch context must be preserved.
4. The assembled ROM becomes the start of the 144 KiB cartridge buffer. Arduino CLI compiles for a generic RP2040 with 16 MiB flash, a 15 MiB filesystem, 250 MHz clock, TinyUSB and the W25Q080 boot stage. The exact board options are in `BOARD`.
5. The script checks that the 4 KiB ROM appears exactly once in the UF2 payload before writing the final file. The intermediate `Build/menu.bin` requires the Pico bus protocol and cannot run as a standalone game.

## Troubleshooting

- **Revision mismatch or patch failure** — Use a fresh cache, for example `python3 build.py --cache ~/.cache/picoa10400-clean`. Check that Git preserved the patch line endings.
- **Unknown board options** — Check that `arduino-cli core list` shows `rp2040:rp2040` version 5.6.0.
- **Low memory warning** — The reference build uses 240,764 bytes of global RAM (91%), leaving 21,380 bytes. Test large folders and game loading after increasing any buffer size.
- **No boot drive** — Check the USB data cable and repeat the BOOTSEL sequence with the cartridge removed from the console.

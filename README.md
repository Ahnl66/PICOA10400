# PICOA10400

Firmware for Andrea Ottaviani’s [PicoA10400 multicart](https://github.com/aotta/PicoA10400), with a custom **Atari 2600 PAL** menu for the RP2040 board. The cartridge also supports the Atari 7800. This project focuses on the 2600 menu. The 7800 path has not been tested here.

[Download the latest firmware](https://github.com/Ahnl66/PICOA10400/releases/latest) or [build it locally](#build).

## Menu

![PAL menu with eight filenames in the emulator](docs/menu-v0.0.5.png)

- Eight entries per page with a green selection bar.
- The same text pixels are drawn every frame to avoid alternating-letter flicker.
- The 13-scanline font uses thicker horizontal strokes and wider letters where needed. Only the selected name scrolls, after a pause of about 1.2 seconds.
- The current directory stays on screen while the Pico prepares the next one.
- The title reads **PICO A10400** and the status bar reads **V.0.5 AHNL66**.

Move the joystick up or down to select an entry. Press Fire to open a folder or start a game. Select `..` to go up one level.

## Build

Use the **RP2040 Purple clone with 16 MiB flash** specified by the original cartridge design. Check the [upstream hardware notes](https://github.com/aotta/PicoA10400#readme) before connecting a board. The original green Pico has a different pinout. This build targets neither Pico 2 nor NTSC.

Install Git, Python 3, [MADS](https://github.com/tebe6502/Mad-Assembler) and [Arduino CLI](https://github.com/arduino/arduino-cli). Put the executables on your PATH. See the [build guide](docs/BUILD.md) for tested versions and macOS instructions.

```sh
git clone https://github.com/Ahnl66/PICOA10400.git
cd PICOA10400
INDEX=https://github.com/earlephilhower/arduino-pico/releases/download/global/package_rp2040_index.json
arduino-cli core update-index --additional-urls "$INDEX"
arduino-cli core install rp2040:rp2040@5.6.0 --additional-urls "$INDEX"
python3 build.py
```

The first build downloads three pinned Git dependencies. The file to flash is **`Build/PicoA10400-RP2040-PAL-AHNL66.uf2`**.

## Install and test

1. Back up the cartridge files. Turn off the console and remove the cartridge.
2. Hold BOOTSEL while connecting the RP2040 to the computer with a USB data cable. Release the button when the boot drive appears.
3. Copy the UF2 to the **RPI-RP2** drive. Wait for the board to reboot. Do not copy the UF2 to the game volume.
4. Disconnect USB, insert the cartridge in the correct orientation for the Atari 2600 and power on. Check the title and status bar.

See [menu design and test checklist](docs/MENU.md) for naming limits, display timing and folder navigation tests.

## Credits and license

Based on [PicoA10400 by Andrea Ottaviani](https://github.com/aotta/PicoA10400) and the [UnoCart-2600 project by Robin Edwards](https://github.com/robinhedwards/UnoCart-2600). The build uses Adafruit’s [SdFat](https://github.com/adafruit/SdFat) and [SPIFlash](https://github.com/adafruit/Adafruit_SPIFlash) libraries and the [Arduino-Pico core](https://github.com/earlephilhower/arduino-pico).

See [LICENSE](LICENSE) for the GNU GPL v3. External tools and dependencies retain their respective licenses. No game ROMs are included.

# Atari 2600 menu design

The RP2040 prepares text pixels. The Atari 6507 reads six bytes per scanline and writes them to the TIA player registers. Both players repeat three times, giving 48 independent horizontal pixels. All thirteen scanlines of each glyph are drawn in every frame.

The title and footer use twelve fixed-width cells. Filenames use narrower advances for spaces, punctuation and some letters. The number of visible characters depends on the name. Wide letters such as M and N use four pixels plus a spacer, so long names can start scrolling earlier than in V0.0.3. The selected row moves four pixels per step after 60 PAL frames, pauses at the end and returns to the beginning.

## Files and directories

Keep names within 47 ASCII bytes including the extension. The firmware uses 48-byte name slots with a terminating zero. Longer names can be truncated and may fail to open. Lowercase ASCII is displayed in uppercase. Unsupported glyphs appear as underscores. The directory limit is 85 entries including the parent entry when present. Keep the directory path including its trailing slash within 127 bytes.

The Pico builds the next directory in the inactive half of a two-page menu buffer. The Atari checks the published page during vertical blanking. The active page remains readable until the switch. Both pages reuse memory reserved for games.

## Cartridge reads

| Address | Purpose |
| --- | --- |
| `$1720–$1777` | Select one of 85 entries, the title, the footer or a blank row |
| `$1780–$17CD` | Read 78 bytes for the selected row |
| `$1C00–$1C54` | Read the folder flag and maximum scroll offset |
| `$1D01–$1D2F` | Select a nonzero scroll offset |
| `$1D80` | Read the published page bit and entry count |

The 6507 assembly accesses these locations through their high-address mirrors. Preserve the cycle timing of the Raster macro when changing the display code.

## Hardware regression checklist

- Check the title, footer and eight rows on a PAL display. Compare repeated letters at different positions.
- Move between the first and second rows. The text baseline should stay fixed.
- Select a long name and wait. Only the highlighted row should scroll. Move away and check that it resets.
- Open a nested directory and return using `..`. Watch for blank frames, stale entries or a loading screen.
- Check a directory with fewer than eight entries and one with multiple pages. Move down from entry eight to entry nine and back up. Check that left and right step by eight entries.
- Launch a known working game from a subfolder and power-cycle back to the menu.

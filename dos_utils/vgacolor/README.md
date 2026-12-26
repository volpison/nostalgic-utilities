# vgacolor — Interactive 24-Bit to 18-Bit VGA Perceptual Palette Studio

A lightweight, FPU-free **16-bit MS-DOS `.COM` utility** written in **FASM (Flat Assembler)** for designing, visually comparing, and exporting 16-color VGA text-mode palettes (`PALETTE.INC`).

A "Nostalgic Utility" that is also a small laboratory for studying how computer graphics and color work.

---

## Why This Exists

Standard sRGB colors are usually written in **24-bit** (`0..255` per channel, 16.7 million colors), while the IBM VGA DAC only holds **18-bit** colors (`0..63` per channel, 262,144 colors). Reducing one to the other is called **color quantization** (bit depth reduction).

The quickest conversion, `c >> 2`, simply drops the two lowest bits. **`vgacolor`** instead keeps your 24-bit target (`#RRGGBB`) separate from the hardware value, and searches for a close DAC color by how it is *perceived*.

Three colors are involved, and they are not always the same:

| Stage | Example (Tyrian Purple) | Controlled by |
| :--- | :--- | :--- |
| The color you ask for | `#66023C` | You |
| The color the DAC stores | `25, 1, 15` (= `#65043C`) | `vgacolor` |
| The color you see | Depends on monitor or emulator | Your display settings |

---

## How the Matching Works

1. **Exact colors stay exact.** If the DAC can show the color as it is, no search is done (warmth boost off).
2. **Pure grays** are rounded directly: `(v * 63 + 127) / 255`.
3. **Everything else** is searched among the DAC colors within 4 steps of `c >> 2` on each channel. Each candidate is expanded back to 8 bits with `(v << 2) | (v >> 4)` and compared on three axes:

| Axis | Formula | Weight of squared error |
| :--- | :--- | :--- |
| Luma (brightness) | `3R + 6G + B` | 1 |
| Red-Green | `R - G` | 16 |
| Yellow-Blue | `((R + G) >> 1) - B` | 8 |

### Warmth Boost (Optional, `W`)

For very light colors (luma above 2150, out of 2550) with a noticeable yellow or blue tint, the boost multiplies the Yellow-Blue target by `1.95`. It is **off by default**, because it deliberately moves away from the original color.

| Input | Boost off | Boost on |
| :--- | :--- | :--- |
| `#FFFBEB` | `63, 62, 58` | `63, 62, 54` |
| `#FFF4E0` | `63, 60, 55` | `63, 61, 52` |

Toggling reconverts all 16 slots from their 24-bit targets.

---

## Features

- **24-Bit Controls:** Adjust `R`, `G`, and `B` in `0..255` while viewing the read-only `0..63` DAC values.
- **Direct Hex Input:** Type any `#RRGGBB` color, with backspace editing.
- **No FPU Needed:** Integer math only. Requires an 80386 or better with VGA.
- **16 Background Colors:** Disables the blink attribute (`INT 10h / AX=1003h`) so every slot can be previewed as a solid background.
- **Full-Screen Preview:** Slot `0` is the screen background, so editing it shows the color across the whole screen.
- **`PALETTE.INC` Round-Trip:** Save your palette as FASM `db R, G, B` lines, or load it again for further editing.

---

## Project Structure

```text
src_asm/
├── vgacolor.asm    # Main entry point (org 0x100), BIOS init, event loop
├── input.inc       # Navigation, +/- adjustments, hex entry, warmth toggle, reset
├── color.inc       # Perceptual matcher & VGA DAC BIOS programming
├── ui.inc          # Direct B800h text-mode rendering (swatches, sliders, readouts)
├── fileio.inc      # DOS INT 21h save/load routines for PALETTE.INC
└── data.inc        # Initialized variables, UI strings, and BSS buffers
```

---

## Building & Running

### Requirements

- [FASM (Flat Assembler)](https://flatassembler.net) for building;
- MS-DOS, FreeDOS, or a virtualized environment. Nick Volpison strongly recommends [DOSBox Staging](https://www.dosbox-staging.org/).

### Compile

```bash
fasm vgacolor.asm vgacolor.com
```

### Run in DOS / DOSBox

```dos
vgacolor.com
```

### Comparing Colors in DOSBox Staging

Version 0.83 imitates the look of period monitors by default. For VGA this gives a cooler, bluish white, so colors will not match the same hex code in your browser. To compare them, edit `dosbox-staging.conf` and restart:

```ini
[render]
image_adjustments = off
```

This setting works with OpenGL output. Turn it back on to see the 90s monitor look. See the [color and image adjustments manual](https://www.dosbox-staging.org/0.83/manual/graphics/rendering/colour-and-image-adjustments/).

---

## Keyboard Controls

| Key | Action |
| :--- | :--- |
| `TAB` | Cycle active palette slot (`0`–`F`) |
| `UP` / `DOWN` | Select channel (`R`, `G`, or `B`) |
| `LEFT` / `RIGHT` | Decrease / increase channel by `1` (`0..255`) |
| `PGUP` / `PGDN` | Increase / decrease channel by `16` |
| `#` or `H` | Type a 6-digit hex color (`ENTER` to apply, `ESC` to cancel) |
| `W` | Toggle the warmth boost |
| `S` | Save the 16-color palette to `PALETTE.INC` |
| `L` | Load `PALETTE.INC` into all 16 slots |
| `R` | Reset to the default VGA palette and turn the boost off |
| `ESC` | Restore text mode and exit to DOS |

---

## Output Format (`PALETTE.INC`)

Pressing `S` writes 16 lines of `0..63` DAC triplets to the current directory, replacing any existing `PALETTE.INC`. They are ready for `INT 10h / AX=1010h` or ports `3C8h` / `3C9h`:

```fasm
    db 60, 57, 49
    db 15, 31, 47
    ; ... (16 slots total)
```

Only DAC values are saved, not your 24-bit targets. **Save with the warmth boost off** unless you want the warm version: loading a boosted palette with the boost on can boost it again.

---

## License

MIT License — feel free to use, modify, and include `PALETTE.INC` outputs in your own DOS demos, TUIs, and retro tools.

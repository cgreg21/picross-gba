# Picross GBA

Native Game Boy Advance version of Picross.

## Build

Install devkitPro with the Game Boy Advance development tools (`gba-dev`), Butano,
Python 3 and Pillow (`python3-pil` on Debian/Ubuntu). From the repository root:

```sh
git clone https://github.com/GValiente/butano.git
cd gba
cargo +nightly build -Z build-std=core --target thumbv4t-none-eabi --release
make
```

The Butano dependency is pinned to a tested upstream commit in GitHub Actions.

The ROM is generated at `gba/picross-gba.gba` and published in the repository as `dist/picross-gba.gba` after a successful build. Run it in a GBA emulator or on compatible flash-cartridge hardware.

## Controls

| Button | Action |
| --- | --- |
| D-pad | Move cursor |
| A | Fill cell |
| B | Mark cell empty |
| L | Undo last move |
| R | Redo last move |
| Start | Pause / resume |
| Select | Restart board |

## Title screen

- Left / Right: select grid size.
- Up / Down: select puzzle difficulty.
- Start: begin a puzzle.

## Current implementation

- Butano initializes and updates the main frame loop; the current renderer still uses the native 240 × 160 GBA Mode 3 framebuffer.
- Native 240 × 160 display using GBA Mode 3.
- Selectable 5 × 5, 10 × 10, 15 × 15 and 20 × 20 grids.
- Three heuristic puzzle difficulty levels.
- Automatic error marking and completed-line crossing.
- Forge-themed HUD showing the current floor, resolved-cell percentage and mistake count.
- Selected row and column clues are highlighted; completed clues turn green.
- 16-step undo and redo history for board edits.
- Title, pause and victory screens.
- SRAM persistence for the board, mistakes and progress counter.

This is an independent native port. The original browser project is not modified.


## Original Picross graphics

The four original cell sprites are kept in `assets/` and converted during the
GBA build with grit into native 16-bit bitmap data:

- `picross-cell-filled.png`: filled cell
- `picross-cell-filled-solved.png`: filled cell on completed lines
- `picross-cell-cross.png`: empty/crossed cell
- `picross-cell-cross-error.png`: incorrect fill feedback

The renderer scales these source sprites to the current GBA grid cell size.

## Original dwarf UI textures

The original UI textures from `cgreg21/picross` are preserved in `assets/`:

- `dwarf-stone-panel.png`: stone panel source (1024 × 1024).
- `dwarf-bronze-active.png`: active bronze frame source (1024 × 1024).
- `dwarf-iron-button.png`: iron button source (1024 × 1024).
- `dwarf-gold-button.png`: gold call-to-action source (1024 × 1024).

The build converts each source with its original 9-slice border into a 96 × 96
RGB555 sprite. The stone panel is rendered behind the board and title screen;
bronze and iron textures mark the selected grid size and difficulty; the gold
texture is used for the title action and pause/victory overlays. The original forge banner is cropped to 144 × 54 pixels for the title screen.
All five generated sprites occupy about 87.2 KiB in the ROM. Python 3 and Pillow
are required at build time.

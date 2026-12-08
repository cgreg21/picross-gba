# Picross GBA

Native Game Boy Advance version of Picross.

## Build

Install devkitPro with the Game Boy Advance development tools (`gba-dev`), then:

```sh
cd gba
make
```

The ROM is generated at `gba/picross-gba.gba`. Run it in a GBA emulator or on compatible flash-cartridge hardware.

## Controls

| Button | Action |
| --- | --- |
| D-pad | Move cursor |
| A | Fill cell |
| B | Mark cell empty |
| Start | Pause / resume |
| Select | Restart board |

## Current implementation

- Native 240 × 160 display using GBA Mode 3.
- 10 × 10 Picross grid with row and column clues.
- D-pad and hardware-button input.
- Title, pause and victory screens.
- SRAM persistence for the board and progress counter.

This is an independent native port. The original browser project is not modified.

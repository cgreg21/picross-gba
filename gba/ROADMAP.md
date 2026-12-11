# Picross GBA Roadmap

## Completed

### Core gameplay
- Native GBA game loop, puzzle engine, input handling and renderer (C++ with Butano).
- Native 240 × 160 display.
- Selectable 5 × 5, 10 × 10, 15 × 15 and 20 × 20 grids.
- Three heuristic puzzle difficulty levels.
- Automatic error marking and completed-line crossing.
- 16-step undo and redo history for board edits.

### Interface
- Forge-themed HUD showing current floor, resolved-cell percentage and mistake count.
- Selected row and column clues highlighted; completed clues turn green.
- Title, pause and victory screens.
- Original Picross cell sprites and dwarf UI textures converted with grit at build time.

### Persistence and build
- SRAM persistence for the board, mistakes and progress counter.
- ROM build via devkitPro, Butano and Python/Pillow, with CI publishing `dist/picross-gba.gba`.

## Planned

- To be defined. Add upcoming features here, one bullet per item.

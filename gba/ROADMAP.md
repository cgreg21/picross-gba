# Picross GBA Roadmap

## Completed

### Core gameplay
- Native GBA game loop, puzzle engine, input handling and renderer (C++ with Butano).
- Native 240 × 160 display.
- Selectable 5 × 5, 10 × 10, 15 × 15 and 20 × 20 grids; 20 × 20 boards scroll vertically so clues stay readable.
- Three heuristic puzzle difficulty levels.
- Wrong fills are marked as errors and counted as mistakes; completed lines are crossed automatically.
- Hold A or B while moving to fill or cross several cells.
- 16-step undo and redo history for board edits.
- Smart hint (Select).
- Start help from the browser version: WITH HELP reveals one row and one column before the timer starts.

### Expedition mode
- Floor-by-floor runs with hearts, iron wards, runes and a boss every fifth floor.
- Camp with clan selection (Prospector, Warden, Runecaster).
- Shop with relics (Mithril Pick, Rune Compass, Ember Heart) and boosts (Rune Hint, Iron Ward, Lucky Ore).
- Gold rewards, best floor and boss sigils.

### Interface
- Parchment-and-wood interface drawn in the bitmap layer, with sprite text.
- Title menu: Continue, New game, Expedition, Options, Stats, Rules and Credits.
- Options (grid size, difficulty, erase data), Stats (best time per size and difficulty), two-page Rules and Credits.
- Play HUD with puzzle or floor number, size, difficulty, timer, mistakes and hints (or hearts, wards and runes) and progress.
- Pause menu and result screens with rank, new best time and expedition rewards.

### Persistence and build
- SRAM persistence for the free play and expedition boards (cursor, timer, hints), campaign profile, stats and options.
- ROM build via devkitPro, Butano and Python/Pillow in GitHub Actions, publishing `dist/picross-gba.gba`.
- Host simulator with a scripted full-game playthrough (screenshots and SRAM checks).
- Generated fantasy background music and UI sound effects with Music / Sound options.

## Planned

- Remove the legacy asset conversions that the new interface no longer uses (cell sprites, panel textures).

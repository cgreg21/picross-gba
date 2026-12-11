# Picross GBA

Native Game Boy Advance version of Picross.

## Build

Install devkitPro with the Game Boy Advance development tools (`gba-dev`), Butano,
Python 3 and Pillow (`python3-pil` on Debian/Ubuntu). From the repository root:

```sh
git clone https://github.com/GValiente/butano.git
cd gba
make
```

The Butano dependency is pinned to a tested upstream commit in GitHub Actions.

The ROM is generated at `gba/picross-gba.gba` and published in the repository as `dist/picross-gba.gba` after a successful build. Run it in a GBA emulator or on compatible flash-cartridge hardware.

## Controls

| Button | Action |
| --- | --- |
| D-pad | Move cursor |
| A | Fill cell (hold and move to fill several cells) |
| B | Cross cell (hold and move to cross several cells) |
| L | Undo last move |
| R | Redo last move |
| Start | Pause menu (resume, restart, main menu or camp) |
| Select | Smart hint (costs a rune during an expedition) |

## Menus

Up / Down selects an item, A opens it and B goes back.

- Title: Continue, New game, Expedition, Options, Stats, Rules and Credits.
- Options: grid size and difficulty used by New game (Left / Right or A),
  Music and Sound on / off, and Erase data (press A twice).
- Stats: solved puzzles, win streak, best floor, boss sigils and the best time
  per grid size and difficulty.
- Rules: two pages (A or Left / Right turns the page).
- Expedition camp: start or continue a run, choose a clan, visit the shop or
  abandon the current run.

## Current implementation

- The game loop, puzzle engine, input handling and renderer are implemented in C++ using Butano.
- Native 240 × 160 display managed by Butano.
- Selectable 5 × 5, 10 × 10, 15 × 15 and 20 × 20 grids; 20 × 20 boards scroll
  vertically so the clues stay readable.
- Three heuristic puzzle difficulty levels.
- Wrong fills are marked as errors and counted as mistakes; completed lines are crossed automatically.
- HUD with puzzle or floor number, grid size, difficulty, timer, mistakes and
  hints (hearts, wards and runes during an expedition) and progress.
- Selected row and column clues are highlighted; completed clues are dimmed.
- 16-step undo and redo history for board edits.
- Expedition mode: floors with hearts, boss floors, gold, clans, relics and boosts.
- Pause menu and result screens with rank, new best time and expedition rewards.
- SRAM persistence for both boards (cursor, timer, hints), the expedition profile, stats and options.
- Looping fantasy background theme and UI sound effects (Maxmod), each switchable in Options.
- Start help, as in the web version: each new or restarted puzzle first offers
  WITH HELP (one random row and one random column are revealed cell by cell,
  counted as one hint) or NO HELP (B). The timer starts afterwards.

This is an independent native port. The original browser project is not modified.

## Testing

- Core tests (puzzle engine, no GBA needed):

  ```sh
  g++ -std=c++17 -Wall -Wextra -Werror -Isource tests/core/*.cpp source/core/*.cpp -o core-tests
  ./core-tests
  ```

- Host simulator: `python3 tools/run_sim.py` builds the game against a PC
  implementation of the platform layer (`tests/sim/`), plays
  `tests/scenario/playthrough.txt` and writes PNG shots to `build/sim/shots`.
  Options: `--script`, `--out`, `--sram`, `--no-run`. It needs the Butano
  checkout (font) and the generated title artwork.
- Scenario commands: `wait N`, `press KEYS [COUNT]`, `hold KEYS N`, `shot NAME`,
  `solve free|run`, `mistake free|run [N]`, `expect8 OFFSET VALUE`,
  `expect16 OFFSET VALUE` and `end` (SRAM offsets from `source/butano/picross_save.h`).
- GitHub Actions runs the core tests and the simulator, builds the ROM, then plays
  the same scenario on the ROM in headless mGBA (`tests/e2e/mgba_e2e.cpp`).
  Screenshots are uploaded as the `sim-screenshots` and `mgba-screenshots` artifacts.

## Graphics

The interface skin comes from the Dwarf Picross sprite sheet
`assets/dwarf-picross-sheet.png`. `tools/generate_skin.py` cuts it at build
time into RGB555 pictures (logo, icons, shop items, trophy, chest, dwarf face),
9-slice frames (navy panel with gold border, parchment, buttons) and a stone
backdrop, written to the generated `source/picross_skin_data.h`.
`source/game/ui/picross_skin.h` paints them into the 16-bit bitmap layer. Board,
clues and digits use the navy, gold and parchment palette from
`source/game/picross_game_style.h`; labels use Butano's 8 × 8 sprite font.
`tools/run_sim.py` regenerates the header when it is missing or outdated.

To avoid flashes, drawing goes to an EWRAM back buffer
(`source/butano/picross_bitmap.bn_iwram.cpp`, ARM code in IWRAM for speed):
each frame only the changed line spans
are copied to the visible bitmap right after VBlank, together with sprites.

## Audio

`tools/generate_audio.py` synthesizes every sound at build time into the
generated `audio/` folder, which Butano converts with Maxmod:

- `picross_theme.mod`: original 4-channel ProTracker theme in D dorian
  (ocarina lead, harp, bass and soft percussion, about 67 s, looping).
- `sfx_*.wav`: menu move / select / back, fill, cross, mistake, hint, coin,
  victory and defeat jingles (the music is lowered during jingles).

`source/butano/picross_audio.h` plays them; the simulator only counts sounds.
Music and sounds are paused while a puzzle is generated, because the game loop
blocks and the mixing buffer would otherwise repeat.

## Original Picross graphics

The four original cell sprites are kept in `assets/` and still converted during
the GBA build with grit, although the new interface no longer uses them:

- `picross-cell-filled.png`: filled cell
- `picross-cell-filled-solved.png`: filled cell on completed lines
- `picross-cell-cross.png`: empty/crossed cell
- `picross-cell-cross-error.png`: incorrect fill feedback

## Original dwarf UI textures

The original UI textures from `cgreg21/picross` are preserved in `assets/`:

- `dwarf-stone-panel.png`: stone panel source (1024 × 1024).
- `dwarf-bronze-active.png`: active bronze frame source (1024 × 1024).
- `dwarf-iron-button.png`: iron button source (1024 × 1024).
- `dwarf-gold-button.png`: gold call-to-action source (1024 × 1024).

The build converts each source with its original 9-slice border into a 96 × 96
RGB555 sprite; these panel sprites are legacy and unused by the new interface.
The original forge banner is cropped to 144 × 54 pixels (legacy, unused).
Python 3 and Pillow are required at build time.

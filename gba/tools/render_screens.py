#!/usr/bin/env python3
"""Render every GBA game screen as a PNG mockup, using the palette and layout of the C++ code.

Output: gba/ui-mockup/screens/*.png (240x160 GBA screen, scaled x3 for readability).
"""
from pathlib import Path

from PIL import Image, ImageDraw, ImageFont

ROOT = Path(__file__).resolve().parents[2]
OUT = ROOT / "gba" / "ui-mockup" / "screens"
W, H, SCALE = 240, 160, 3

BG = (19, 17, 26)
PANEL = (48, 39, 43)
STONE = (91, 77, 70)
LINE = (145, 122, 91)
GOLD = (240, 190, 83)
TEXT = (242, 226, 190)
MUTED = (155, 143, 126)
FILLED = (191, 123, 53)
CROSSED = (95, 76, 69)
GREEN = (103, 169, 105)
BRONZE = (130, 84, 40)
IRON = (70, 70, 80)
DARK = (69, 26, 3)

FONT_SMALL = ImageFont.load_default(size=8)
FONT_BIG = ImageFont.load_default(size=16)


class Screen:
    def __init__(self):
        self.img = Image.new("RGB", (W, H), BG)
        self.d = ImageDraw.Draw(self.img)
        self.background()

    def background(self):
        # Vertical gradient standing in for the title background artwork.
        for y in range(H):
            t = y / H
            color = tuple(int(BG[i] * (1 - t) + PANEL[i] * t) for i in range(3))
            self.d.line([(0, y), (W, y)], fill=color)

    def panel(self, x, y, w, h, fill, radius=6):
        self.d.rounded_rectangle([x, y, x + w - 1, y + h - 1], radius=min(radius, 6),
                                 fill=fill, outline=LINE)

    def text(self, x, y, s, color=TEXT, big=False):
        self.d.text((x, y), s, fill=color, font=FONT_BIG if big else FONT_SMALL)

    def save(self, name):
        OUT.mkdir(parents=True, exist_ok=True)
        self.img.resize((W * SCALE, H * SCALE), Image.NEAREST).save(OUT / f"{name}.png")


def title():
    s = Screen()
    s.panel(8, 12, 224, 136, STONE, 23)
    s.panel(18, 24, 88, 52, IRON)
    s.text(18, 82, "DWARF", GOLD, True)
    s.text(18, 98, "PICROSS GBA", TEXT)
    s.text(18, 119, "A DIG, B MARK", MUTED)
    s.panel(112, 15, 108, 131, IRON, 18)
    s.text(132, 21, "MAIN MENU", GOLD)
    items = ["NEW GAME", "CONTINUE", "EXPEDITION", "STATS", "RULES", "OPTIONS", "CREDITS"]
    for i, label in enumerate(items):
        y = 36 + i * 15
        selected = i == 0
        s.panel(120, y, 92, 14, GOLD if selected else BRONZE, 6)
        color = DARK if selected else (MUTED if i == 1 else TEXT)
        s.text(126, y + 4, label, color)
    s.text(18, 151, "UP DOWN SELECT", TEXT)
    s.save("01-titre")


def options():
    s = Screen()
    s.panel(20, 15, 200, 130, STONE, 23)
    s.text(88, 25, "OPTIONS", GOLD, True)
    s.text(42, 59, "GRID SIZE")
    s.panel(119, 53, 65, 20, BRONZE)
    s.text(144, 60, "10", GOLD)
    s.text(42, 88, "DIFFICULTY")
    s.panel(119, 82, 75, 20, IRON)
    s.text(129, 89, "MEDIUM", GREEN)
    s.text(42, 119, "LEFT RIGHT / UP DOWN", MUTED)
    s.text(85, 151, "B BACK")
    s.save("02-options")


def credits():
    s = Screen()
    s.panel(20, 15, 200, 130, STONE, 23)
    s.text(91, 28, "CREDITS", GOLD, True)
    s.text(48, 62, "DWARF PICROSS GBA")
    s.text(63, 81, "BUILT WITH BUTANO", MUTED)
    s.text(63, 99, "THANKS FOR PLAYING", GREEN)
    s.text(85, 151, "B BACK")
    s.save("03-credits")


def expedition():
    s = Screen()
    s.panel(16, 12, 208, 136, STONE, 23)
    s.text(72, 22, "EXPEDITION", GOLD, True)
    s.text(32, 31, "RUN ACTIVE", GREEN)
    s.text(174, 31, "3", GOLD)
    s.text(188, 31, "F", GOLD)
    s.text(32, 49, "MOUNTAIN FORGE")
    s.text(32, 66, "GOLD", MUTED)
    s.text(68, 66, "120", GOLD)
    s.text(130, 66, "BEST FLOOR", MUTED)
    s.text(196, 66, "5", GREEN)
    s.text(32, 88, "CHOOSE YOUR CLAN")
    classes = [("PROSPECTOR", "GOLD +20%"), ("WARDEN", "+1 HEART"), ("RUNECASTER", "FREE HINT")]
    for i, (name, bonus) in enumerate(classes):
        x = 25 + i * 64
        selected = i == 1
        s.panel(x, 101, 60, 25, GOLD if selected else IRON, 6)
        s.text(x + 4, 106, name, DARK if selected else TEXT)
        s.text(x + 5, 117, bonus, DARK if selected else MUTED)
    s.text(30, 135, "LEFT RIGHT  A START  B BACK")
    s.save("04-expedition")


def stats():
    s = Screen()
    s.panel(20, 15, 200, 130, STONE, 23)
    s.text(91, 25, "STATS", GOLD)
    s.text(40, 44, "SOLVED", MUTED)
    s.text(120, 44, "12", GREEN)
    s.text(40, 58, "STREAK", MUTED)
    s.text(120, 58, "3", GREEN)
    for x, label in ((86, "EASY"), (124, "MED"), (162, "HARD")):
        s.text(x, 76, label, MUTED)
    rows = [("5X5", ["02:14", "03:40", "--"]), ("10X10", ["--", "09:05", "14:30"]),
            ("15X15", ["--", "--", "--"]), ("20X20", ["--", "--", "--"])]
    for r, (size, times) in enumerate(rows):
        y = 88 + r * 12
        s.text(40, y, size)
        for c, t in enumerate(times):
            s.text(86 + c * 38, y, t, MUTED if t == "--" else TEXT)
    s.text(85, 151, "B BACK")
    s.save("05-stats")


def rules():
    s = Screen()
    s.panel(12, 10, 216, 140, STONE, 23)
    s.text(92, 18, "RULES", GOLD)
    lines = [
        (36, "1 READ THE RUNES", GOLD), (48, "NUMBERS ARE GOLD RUNS", TEXT),
        (60, "2 A FILLS, B CROSSES", GOLD), (72, "CROSS ROCK KNOWN EMPTY", TEXT),
        (84, "3 NO GUESSING NEEDED", GOLD), (96, "EVERY STONE IS SOLVABLE", TEXT),
        (112, "SEL HINT L UNDO R REDO", MUTED), (124, "SEL+B RESTART BOARD", MUTED),
    ]
    for y, label, color in lines:
        s.text(22, y, label, color)
    s.text(85, 151, "B BACK")
    s.save("06-regles")


def play(name, overlay=None):
    s = Screen()
    cell, x0, y0 = 12, 80, 56
    # 0 empty, 1 filled, 2 crossed
    state = [
        [1, 1, 0, 1, 1],
        [0, 1, 1, 1, 0],
        [0, 0, 2, 0, 0],
        [1, 0, 1, 0, 1],
        [1, 1, 0, 1, 1],
    ]
    col_clues = ["1", "2", "3", "2", "1"]
    row_clues = ["2 2", "3", "1", "1 1", "2 2"]
    s.text(8, 8, "STONE 5X5", GOLD)
    s.text(160, 8, "TIME 00:42", TEXT)
    for i, clue in enumerate(col_clues):
        s.text(x0 + i * cell + 3, y0 - 14, clue, GOLD)
    for i, clue in enumerate(row_clues):
        s.text(x0 - 26, y0 + i * cell + 2, clue, GOLD)
    for r, row in enumerate(state):
        for c, v in enumerate(row):
            x, y = x0 + c * cell, y0 + r * cell
            fill = FILLED if v == 1 else CROSSED if v == 2 else PANEL
            s.d.rectangle([x, y, x + cell - 1, y + cell - 1], fill=fill, outline=LINE)
    s.d.rectangle([x0 + 2 * cell, y0 + 3 * cell, x0 + 3 * cell - 1, y0 + 4 * cell - 1],
                  outline=GOLD, width=2)
    s.text(8, 140, "A FILL B CROSS SEL HINT", MUTED)
    if overlay:
        heading, hint = overlay
        s.panel(40, 50, 160, 60, STONE, 16)
        s.text(94, 60, heading, GOLD, True)
        s.text(70, 84, hint, TEXT)
    s.save(name)


def main():
    title()
    options()
    credits()
    expedition()
    stats()
    rules()
    play("07-jeu")
    play("08-pause", ("PAUSED", "START RESUME"))
    play("09-victoire", ("WELL DONE", "START NEXT"))
    print(f"Ecrans generes dans {OUT}")


if __name__ == "__main__":
    main()

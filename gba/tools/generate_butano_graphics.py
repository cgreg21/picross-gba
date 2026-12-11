#!/usr/bin/env python3
"""Prepare the forge banner as three native Butano sprites."""
from pathlib import Path
from PIL import Image

ROOT = Path(__file__).resolve().parents[1]
SOURCE = ROOT / "assets" / "dwarf-forge-banner.png"
GRAPHICS = ROOT / "graphics"
FRAME = 64
BANNER = (144, 54)
PANELS = (
    ("dwarf-stone-panel.png", "picross_panel_stone", 248),
    ("dwarf-bronze-active.png", "picross_panel_bronze", 216),
    ("dwarf-iron-button.png", "picross_panel_iron", 144),
    ("dwarf-gold-button.png", "picross_panel_gold", 144),
)
PATCH = 16


def save_sprite(name, sheet, width, height, bpp=8):
    rgb = Image.new("RGB", sheet.size, (255, 0, 255))
    rgb.paste(sheet, mask=sheet.getchannel("A"))
    colors = 255 if bpp == 8 else 15
    quantized = rgb.quantize(colors=colors, method=Image.Quantize.FASTOCTREE)
    indexed = Image.new("P", sheet.size)
    palette_size = colors * 3
    palette = [255, 0, 255] + quantized.getpalette()[:palette_size]
    indexed.putpalette(palette + [0] * (768 - len(palette)))
    indexed.putdata([
        0 if alpha < 128 else value + 1
        for value, alpha in zip(quantized.getdata(), sheet.getchannel("A").getdata())
    ])
    indexed.save(GRAPHICS / (name + ".bmp"))
    metadata = '{\n    "type": "sprite",\n    "width": ' + str(width) + ',\n    "height": ' + str(height) + ',\n    "bpp_mode": "bpp_' + str(bpp) + '"\n}\n'
    (GRAPHICS / (name + ".json")).write_text(metadata)


def generate_title_background():
    source = Image.open(SOURCE).convert("RGB")
    target_ratio = 240 / 160
    source_ratio = source.width / source.height
    if source_ratio > target_ratio:
        width = round(source.height * target_ratio)
        left = (source.width - width) // 2
        source = source.crop((left, 0, left + width, source.height))
    else:
        height = round(source.width / target_ratio)
        top = (source.height - height) // 2
        source = source.crop((0, top, source.width, top + height))
    source = source.resize((240, 160), Image.Resampling.LANCZOS)
    pixels = []
    for red, green, blue in source.getdata():
        red, green, blue = (channel * 2 // 5 for channel in (red, green, blue))
        pixels.append((red >> 3) | ((green >> 3) << 5) | ((blue >> 3) << 10))

    output = ROOT / "source" / "picross_title_background.h"
    rows = [", ".join(f"0x{pixel:04X}" for pixel in pixels[i:i + 12])
            for i in range(0, len(pixels), 12)]
    output.write_text(
        "#ifndef PICROSS_TITLE_BACKGROUND_H\n#define PICROSS_TITLE_BACKGROUND_H\n"
        "#include <stdint.h>\n"
        "alignas(4) static const uint16_t picross_title_background[240 * 160] = {\n"
        + ",\n".join(rows)
        + "\n};\n#endif\n"
    )

def generate_panels():
    for filename, name, border in PANELS:
        source = Image.open(ROOT / "assets" / filename).convert("RGBA")
        if source.size != (1024, 1024):
            raise ValueError(f"{filename}: expected 1024x1024, got {source.size}")
        edges = (0, border, 1024 - border, 1024)
        sheet = Image.new("RGBA", (PATCH * 9, PATCH), (255, 0, 255, 0))
        for row in range(3):
            for col in range(3):
                patch = source.crop((edges[col], edges[row], edges[col + 1], edges[row + 1]))
                patch = patch.resize((PATCH, PATCH), Image.Resampling.NEAREST)
                sheet.paste(patch, ((row * 3 + col) * PATCH, 0))
        save_sprite(name, sheet, PATCH, PATCH, 4)


def generate_cursor():
    cursor = Image.new("RGBA", (8, 8), (255, 0, 255, 0))
    color = (255, 236, 128, 255)
    for position in range(8):
        cursor.putpixel((position, 0), color)
        cursor.putpixel((position, 7), color)
        cursor.putpixel((0, position), color)
        cursor.putpixel((7, position), color)
    save_sprite("picross_cursor", cursor, 8, 8, 4)


def main():
    source = Image.open(SOURCE).convert("RGBA")
    if source.size != (1376, 768):
        raise ValueError(f"Unexpected banner size: {source.size}")

    crop_height = round(source.width * BANNER[1] / BANNER[0])
    top = (source.height - crop_height) // 2
    banner = source.crop((0, top, source.width, top + crop_height))
    banner = banner.resize(BANNER, Image.Resampling.NEAREST)

    sheet = Image.new("RGBA", (FRAME * 3, FRAME), (255, 0, 255, 0))
    for index in range(3):
        part = banner.crop((index * 48, 0, (index + 1) * 48, BANNER[1]))
        sheet.paste(part, (index * FRAME + 8, 5))

    GRAPHICS.mkdir(parents=True, exist_ok=True)
    save_sprite("picross_banner", sheet, FRAME, FRAME, 4)
    generate_title_background()
    generate_panels()
    generate_cursor()


if __name__ == "__main__":
    main()

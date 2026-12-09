#!/usr/bin/env python3
"""Convert the original dwarf UI art to compact GBA RGB555 sprites."""
from pathlib import Path
from PIL import Image

ROOT = Path(__file__).resolve().parents[1]
ASSETS = ROOT / "assets"
SOURCE = ROOT / "source"
SIZE = 96
BANNER_SIZE = (144, 54)
TEXTURES = (
    ("dwarf-stone-panel.png", "dwarf_stone_panelBitmap", 248),
    ("dwarf-bronze-active.png", "dwarf_bronze_activeBitmap", 216),
    ("dwarf-iron-button.png", "dwarf_iron_buttonBitmap", 144),
    ("dwarf-gold-button.png", "dwarf_gold_buttonBitmap", 144),
)


def to_rgb555(image: Image.Image) -> list[int]:
    pixels = []
    for red, green, blue, alpha in image.getdata():
        if alpha < 128:
            red, green, blue = 255, 0, 255
        pixels.append((red >> 3) | ((green >> 3) << 5) | ((blue >> 3) << 10))
    return pixels


def convert_nine_slice(path: Path, border: int) -> list[int]:
    image = Image.open(path).convert("RGBA")
    if image.size != (1024, 1024):
        raise ValueError(f"{path.name}: expected 1024x1024, got {image.size}")

    target_border = round(border * SIZE / 1024)
    source_edges = (0, border, 1024 - border, 1024)
    target_edges = (0, target_border, SIZE - target_border, SIZE)
    output = Image.new("RGBA", (SIZE, SIZE), (255, 0, 255, 0))

    for row in range(3):
        for col in range(3):
            crop = image.crop((
                source_edges[col], source_edges[row],
                source_edges[col + 1], source_edges[row + 1],
            ))
            width = target_edges[col + 1] - target_edges[col]
            height = target_edges[row + 1] - target_edges[row]
            crop = crop.resize((width, height), Image.Resampling.NEAREST)
            output.paste(crop, (target_edges[col], target_edges[row]))

    pixels = to_rgb555(output)
    if len(pixels) != SIZE * SIZE:
        raise ValueError(f"{path.name}: invalid 96x96 output")
    return pixels


def convert_banner(path: Path) -> list[int]:
    image = Image.open(path).convert("RGBA")
    if image.size != (1376, 768):
        raise ValueError(f"{path.name}: expected 1376x768, got {image.size}")

    width, height = BANNER_SIZE
    crop_height = round(image.width * height / width)
    top = (image.height - crop_height) // 2
    image = image.crop((0, top, image.width, top + crop_height))
    image = image.resize(BANNER_SIZE, Image.Resampling.NEAREST)

    pixels = to_rgb555(image)
    if len(pixels) != width * height:
        raise ValueError("Invalid 144x54 forge banner output")
    return pixels


def main() -> None:
    SOURCE.mkdir(parents=True, exist_ok=True)
    arrays = [
        (name, convert_nine_slice(ASSETS / filename, border))
        for filename, name, border in TEXTURES
    ]
    arrays.append((
        "dwarf_forge_bannerBitmap",
        convert_banner(ASSETS / "dwarf-forge-banner.png"),
    ))

    header = [
        "#ifndef DWARF_UI_ASSETS_H",
        "#define DWARF_UI_ASSETS_H",
        "#include <stdint.h>",
    ]
    source = ['#include "dwarf_ui_assets.h"']
    for name, pixels in arrays:
        header.append(f"extern const uint16_t {name}[{len(pixels)}];")
        source.append(f"const uint16_t {name}[{len(pixels)}] = {{")
        for start in range(0, len(pixels), 12):
            values = ", ".join(f"0x{value:04X}" for value in pixels[start:start + 12])
            source.append(f"    {values},")
        source.append("};")

    header.append("#endif")
    (SOURCE / "dwarf_ui_assets.h").write_text("\n".join(header) + "\n")
    (SOURCE / "dwarf_ui_assets.c").write_text("\n".join(source) + "\n")
    print("Generated 44,640 RGB555 pixels (87.2 KiB) across five sprites.")


if __name__ == "__main__":
    main()

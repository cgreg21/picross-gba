#!/usr/bin/env python3
"""Prepare the forge banner as three native Butano sprites."""
from pathlib import Path
from PIL import Image

ROOT = Path(__file__).resolve().parents[1]
SOURCE = ROOT / "assets" / "dwarf-forge-banner.png"
GRAPHICS = ROOT / "graphics"
FRAME = 64
BANNER = (144, 54)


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

    rgb = Image.new("RGB", sheet.size, (255, 0, 255))
    rgb.paste(sheet, mask=sheet.getchannel("A"))
    quantized = rgb.quantize(colors=255, method=Image.Quantize.FASTOCTREE)

    indexed = Image.new("P", sheet.size)
    indexed.putdata([value + 1 for value in quantized.getdata()])
    palette = [255, 0, 255] + quantized.getpalette()[:765]
    indexed.putpalette(palette)
    indexed.putdata([
        0 if alpha < 128 else value + 1
        for value, alpha in zip(quantized.getdata(), sheet.getchannel("A").getdata())
    ])

    GRAPHICS.mkdir(parents=True, exist_ok=True)
    indexed.save(GRAPHICS / "picross_banner.bmp")
    (GRAPHICS / "picross_banner.json").write_text(
        '{\n    "type": "sprite",\n    "width": 64,\n    "height": 64,\n    "bpp_mode": "bpp_8"\n}\n'
    )


if __name__ == "__main__":
    main()

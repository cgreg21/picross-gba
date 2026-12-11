#!/usr/bin/env python3
"""Generate GBA source artwork with the OpenAI image API.

Requires the OPENAI_API_KEY environment variable. Outputs PNG files into
gba/assets/, which generate_butano_graphics.py then converts to sprites.
"""
import argparse
import base64
import json
import os
import urllib.request
from io import BytesIO
from pathlib import Path

from PIL import Image

ROOT = Path(__file__).resolve().parents[1]
ASSETS = ROOT / "assets"
API_URL = "https://api.openai.com/v1/images/generations"
MODEL = "gpt-image-1"
STYLE = (
    "Pixel art for a Game Boy Advance game, dwarven forge theme, flat colors, "
    "limited palette of at most 15 colors, no gradients, no text, no anti-aliasing, "
    "clean hard outlines, centered composition."
)

# name: (prompt, API size, final size)
ASSETS_SPEC = {
    "dwarf-forge-banner": (
        "A wide banner of a dwarven forge with an anvil and glowing furnace.",
        "1536x1024", (1376, 768),
    ),
    "dwarf-stone-panel": (
        "A square carved stone panel with a rune-engraved border, for a UI window.",
        "1024x1024", (1024, 1024),
    ),
    "dwarf-bronze-active": (
        "A square bronze plate with a bright engraved border, for an active UI button.",
        "1024x1024", (1024, 1024),
    ),
    "dwarf-iron-button": (
        "A square iron button with riveted border, for a UI button.",
        "1024x1024", (1024, 1024),
    ),
    "dwarf-gold-button": (
        "A square gold button with a golden engraved border, for a UI button.",
        "1024x1024", (1024, 1024),
    ),
}


def request_image(prompt, size, api_key):
    body = json.dumps({
        "model": MODEL,
        "prompt": f"{prompt} {STYLE}",
        "size": size,
        "n": 1,
    }).encode("utf-8")
    request = urllib.request.Request(
        API_URL,
        data=body,
        headers={
            "Authorization": f"Bearer {api_key}",
            "Content-Type": "application/json",
        },
    )
    with urllib.request.urlopen(request, timeout=300) as response:
        payload = json.loads(response.read().decode("utf-8"))
    return Image.open(BytesIO(base64.b64decode(payload["data"][0]["b64_json"]))).convert("RGBA")


def fit(image, final_size):
    """Center-crop to the target aspect ratio, then resize to the final size."""
    target_ratio = final_size[0] / final_size[1]
    if image.width / image.height > target_ratio:
        width = round(image.height * target_ratio)
        left = (image.width - width) // 2
        image = image.crop((left, 0, left + width, image.height))
    else:
        height = round(image.width / target_ratio)
        top = (image.height - height) // 2
        image = image.crop((0, top, image.width, top + height))
    return image.resize(final_size, Image.Resampling.LANCZOS)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("names", nargs="*", help="asset names to generate (default: all)")
    args = parser.parse_args()

    api_key = os.environ.get("OPENAI_API_KEY")
    if not api_key:
        raise SystemExit("OPENAI_API_KEY is not set")

    selected = args.names or list(ASSETS_SPEC)
    unknown = [name for name in selected if name not in ASSETS_SPEC]
    if unknown:
        raise SystemExit(f"Unknown assets: {', '.join(unknown)}")

    ASSETS.mkdir(parents=True, exist_ok=True)
    for name in selected:
        prompt, api_size, final_size = ASSETS_SPEC[name]
        print(f"Generating {name} ({api_size})...")
        image = fit(request_image(prompt, api_size, api_key), final_size)
        image.save(ASSETS / f"{name}.png")
        print(f"Saved assets/{name}.png")


if __name__ == "__main__":
    main()

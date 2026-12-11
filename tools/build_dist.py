"""Build the GBA ROM with the Butano Makefile and publish it to dist/.

Requires devkitARM/devkitPro and the Butano checkout expected by gba/Makefile.
"""

import pathlib
import shutil
import subprocess
import sys

ROOT = pathlib.Path(__file__).resolve().parent.parent
GBA_DIR = ROOT / "gba"
DIST_DIR = ROOT / "dist"
ROM_NAME = "picross-gba.gba"
CANDIDATES = [GBA_DIR / ROM_NAME, ROOT / ROM_NAME]


def validate_rom(path: pathlib.Path) -> None:
    data = path.read_bytes()
    if len(data) < 192:
        sys.exit(f"ROM too small: {path} ({len(data)} bytes)")
    # Fixed value 0x96 at offset 0xB2 in the GBA header.
    if data[0xB2] != 0x96:
        sys.exit(f"Invalid GBA header in {path}")


def main() -> None:
    if shutil.which("make") is None:
        sys.exit("make not found; install devkitPro (devkitARM) and run from a shell that provides make")
    subprocess.run(["make"], cwd=GBA_DIR, check=True)

    rom = next((p for p in CANDIDATES if p.is_file()), None)
    if rom is None:
        sys.exit("Build finished but no ROM was found in gba/ or the repository root")

    validate_rom(rom)
    DIST_DIR.mkdir(exist_ok=True)
    target = DIST_DIR / ROM_NAME
    shutil.copy2(rom, target)
    print(f"ROM written to {target} ({target.stat().st_size} bytes)")


if __name__ == "__main__":
    main()

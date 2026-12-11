#!/usr/bin/env python3
"""Build the host simulator (real game code + gba/tests/sim) and run a scenario.

Shots are written as PNG files; the exit code is the simulator's (0 = pass).
"""
import argparse
import concurrent.futures
import os
import shutil
import subprocess
import sys
from pathlib import Path

GBA = Path(__file__).resolve().parents[1]
REPO = GBA.parent
SOURCE = GBA / "source"
TESTS = GBA / "tests"
BUILD = GBA / "build" / "sim"
FONT = REPO / "butano" / "common" / "graphics" / "common_variable_8x8_font.bmp"
BANNER = GBA / "graphics" / "picross_banner.bmp"
SKIN = SOURCE / "picross_skin_data.h"
SKIN_INPUTS = (GBA / "assets" / "dwarf-picross-sheet.png", GBA / "tools" / "generate_skin.py")
FLAGS = ["-std=c++17", "-O1", "-g", "-Wall", "-Wextra", "-Werror", "-DPICROSS_HOST"]


def parse_args():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--script", type=Path, default=TESTS / "scenario" / "playthrough.txt")
    parser.add_argument("--out", type=Path, default=BUILD / "shots", help="shot directory")
    parser.add_argument("--font", type=Path, default=FONT, help="Butano common_variable_8x8_font.bmp")
    parser.add_argument("--banner", type=Path, default=BANNER if BANNER.exists() else None,
                        help="banner sprite sheet BMP (default: placeholder unless generated)")
    parser.add_argument("--sram", type=Path, help="SRAM file loaded at start if present, written at exit")
    parser.add_argument("--main", type=Path, help="build this file instead of main.cpp and the game sources")
    parser.add_argument("--no-run", action="store_true", help="only build the simulator")
    return parser.parse_args()


def source_files(main):
    if main:
        game = [main]
    else:
        game = [SOURCE / "main.cpp"] + sorted((SOURCE / "game").rglob("*.cpp"))
    core = sorted((SOURCE / "core").glob("*.cpp"))
    harness = sorted((TESTS / "sim").glob("*.cpp")) + sorted((TESTS / "scenario").glob("*.cpp"))
    return game + core + harness


def include_dirs(main):
    dirs = [SOURCE] + sorted(path for path in SOURCE.rglob("*") if path.is_dir())
    dirs += [TESTS / "sim", TESTS / "scenario"]
    if main:
        dirs.append(main.parent)
    return dirs


def compile_one(command):
    return subprocess.run(command, capture_output=True, text=True, encoding="utf-8", errors="replace")


def generate_skin():
    """Regenerates the skin header when it is missing or older than its inputs."""
    if SKIN.exists() and all(SKIN.stat().st_mtime >= path.stat().st_mtime for path in SKIN_INPUTS):
        return
    subprocess.run([sys.executable, str(GBA / "tools" / "generate_skin.py")], check=True)


def build(main):
    generate_skin()
    compiler = os.environ.get("CXX", "g++")
    objects = BUILD / "obj"
    shutil.rmtree(objects, ignore_errors=True)
    objects.mkdir(parents=True)
    includes = [f"-I{path}" for path in include_dirs(main)]
    jobs = []
    for index, source in enumerate(source_files(main)):
        target = objects / f"{index:03d}_{source.stem}.o"
        jobs.append((source, target, [compiler, *FLAGS, *includes, "-c", str(source), "-o", str(target)]))

    with concurrent.futures.ThreadPoolExecutor(max_workers=os.cpu_count() or 2) as pool:
        results = list(pool.map(compile_one, [job[2] for job in jobs]))
    failed = False
    for (source, _, _), result in zip(jobs, results):
        sys.stderr.write(result.stdout + result.stderr)
        if result.returncode != 0:
            print(f"run_sim: cannot compile {source}", file=sys.stderr)
            failed = True
    if failed:
        return None

    executable = BUILD / ("picross_sim.exe" if os.name == "nt" else "picross_sim")
    link = [compiler, *[str(job[1]) for job in jobs], "-o", str(executable)]
    if os.name == "nt":
        link.append("-static")
    if subprocess.run(link).returncode != 0:
        print("run_sim: link failed", file=sys.stderr)
        return None
    print(f"run_sim: built {executable} from {len(jobs)} sources", file=sys.stderr)
    return executable


def run(executable, args):
    out = args.out.resolve()
    out.mkdir(parents=True, exist_ok=True)
    for old_shot in out.glob("*.png"):
        old_shot.unlink()

    env = dict(os.environ)
    env["PICROSS_SIM_SCRIPT"] = str(args.script.resolve())
    env["PICROSS_SIM_OUT"] = str(out)
    env["PICROSS_SIM_FONT"] = str(args.font.resolve())
    env.pop("PICROSS_SIM_BANNER", None)
    env.pop("PICROSS_SIM_SRAM", None)
    if args.banner:
        env["PICROSS_SIM_BANNER"] = str(args.banner.resolve())
    if args.sram:
        env["PICROSS_SIM_SRAM"] = str(args.sram.resolve())
    code = subprocess.run([str(executable)], env=env).returncode
    print(f"run_sim: simulator exit code {code}, shots in {out}", file=sys.stderr)
    return code if 0 <= code <= 255 else 1


def main():
    args = parse_args()
    if args.main:
        args.main = args.main.resolve()
    if not args.no_run:
        for label, path in (("script", args.script), ("font", args.font)):
            if not path.is_file():
                print(f"run_sim: {label} not found: {path}", file=sys.stderr)
                return 2
    executable = build(args.main)
    if executable is None:
        return 2
    return 0 if args.no_run else run(executable, args)


if __name__ == "__main__":
    sys.exit(main())

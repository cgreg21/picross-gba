"""Serve the web emulator page locally.

Serves web/index.html at / and dist/picross-gba.gba at /picross-gba.gba,
matching the layout used by the GitHub Pages deployment.
"""

import argparse
import functools
import http.server
import pathlib
import shutil
import sys

ROOT = pathlib.Path(__file__).resolve().parent.parent
WEB_DIR = ROOT / "web"
ROM_PATH = ROOT / "dist" / "picross-gba.gba"


def build_site(site_dir: pathlib.Path) -> None:
    if not (WEB_DIR / "index.html").is_file():
        sys.exit(f"Missing {WEB_DIR / 'index.html'}")
    if not ROM_PATH.is_file():
        sys.exit(f"Missing {ROM_PATH}; run tools/build_dist.py first")
    if site_dir.exists():
        shutil.rmtree(site_dir)
    site_dir.mkdir(parents=True)
    shutil.copy2(WEB_DIR / "index.html", site_dir / "index.html")
    shutil.copy2(ROM_PATH, site_dir / "picross-gba.gba")


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--host", default="127.0.0.1")
    parser.add_argument("--port", type=int, default=8000)
    args = parser.parse_args()

    site_dir = ROOT / "_site"
    build_site(site_dir)

    handler = functools.partial(
        http.server.SimpleHTTPRequestHandler, directory=str(site_dir)
    )
    server = http.server.ThreadingHTTPServer((args.host, args.port), handler)
    print(f"Serving {site_dir} at http://{args.host}:{args.port}/ (Ctrl+C to stop)")
    try:
        server.serve_forever()
    except KeyboardInterrupt:
        pass
    finally:
        server.server_close()


if __name__ == "__main__":
    main()

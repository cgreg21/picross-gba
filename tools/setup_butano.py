"""Clone the Butano engine at the commit pinned by .github/workflows/gba.yml.

gba/Makefile expects Butano at <repo>/butano, so this script places it there.
"""

import pathlib
import re
import subprocess
import sys

ROOT = pathlib.Path(__file__).resolve().parent.parent
WORKFLOW = ROOT / ".github" / "workflows" / "gba.yml"
BUTANO_DIR = ROOT / "butano"
REPO_URL = "https://github.com/GValiente/butano.git"


def pinned_ref() -> str:
    text = WORKFLOW.read_text(encoding="utf-8")
    match = re.search(r"repository:\s*GValiente/butano\s*\n\s*ref:\s*([0-9a-f]{40})", text)
    if not match:
        sys.exit(f"Could not find the pinned Butano ref in {WORKFLOW}")
    return match.group(1)


def run(*args: str, cwd: pathlib.Path = ROOT) -> None:
    subprocess.run(args, cwd=cwd, check=True)


def main() -> None:
    ref = pinned_ref()
    if (BUTANO_DIR / ".git").is_dir():
        current = subprocess.run(
            ["git", "rev-parse", "HEAD"], cwd=BUTANO_DIR, check=True,
            capture_output=True, text=True,
        ).stdout.strip()
        if current == ref:
            print(f"Butano already at {ref}")
            return
        run("git", "fetch", "origin", cwd=BUTANO_DIR)
    else:
        run("git", "clone", REPO_URL, str(BUTANO_DIR))
    run("git", "checkout", "--detach", ref, cwd=BUTANO_DIR)
    print(f"Butano ready at {BUTANO_DIR} ({ref})")


if __name__ == "__main__":
    main()

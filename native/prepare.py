"""Prepare an isolated native audio preview from the exact upstream revision."""
import json
from pathlib import Path
import shutil
import subprocess

ROOT = Path(__file__).resolve().parent
UPSTREAM = ROOT / "upstream" / "tone3000"
SOURCE = ROOT / "work" / "source"
PIN = "929a400d7d6baf363f9fa647dbf75204371aef81"


def git(*args: str) -> str:
    return subprocess.check_output(
        ["git", "-C", str(UPSTREAM), *args], text=True
    ).rstrip("\n")


def main() -> None:
    if not (UPSTREAM / "CMakeLists.txt").is_file():
        raise SystemExit("Run git submodule update --init --recursive first.")
    if git("rev-parse", "HEAD").strip() != PIN:
        raise SystemExit("Unexpected TONE3000 revision; update submodules.")
    if any(not line.startswith(" ") for line in git("submodule", "status", "--recursive").splitlines()):
        raise SystemExit("Nested upstream submodules are missing or at different revisions.")
    if git("status", "--porcelain", "--untracked-files=no"):
        raise SystemExit("Upstream checkout has tracked modifications; use a clean checkout.")

    changes = json.loads((ROOT / "preview-overrides.json").read_text(encoding="utf-8"))
    # Check every context against the actual source before changing the staging tree.
    updated = {}
    for relative, replacements in changes.items():
        original = (UPSTREAM / relative).read_text(encoding="utf-8")
        for old, new in replacements:
            if original.count(old) != 1:
                raise SystemExit(f"Unexpected upstream context in {relative}: {old!r}")
            original = original.replace(old, new, 1)
        updated[relative] = original

    # Configure/build outputs live elsewhere. Preserve the upstream licence and
    # dependency sources; do not import Git metadata or a developer's API key.
    if SOURCE.exists():
        shutil.rmtree(SOURCE)
    shutil.copytree(UPSTREAM, SOURCE, ignore=shutil.ignore_patterns(".git", ".env", ".env.local"))
    for relative, contents in updated.items():
        (SOURCE / relative).write_text(contents, encoding="utf-8")
    print(f"VTTRIG native audio preview prepared: {SOURCE}")


if __name__ == "__main__":
    main()

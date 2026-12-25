"""Build the Phase 10B companion modules in isolation. Never deploy."""
import os
from pathlib import Path
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[2]
GAME = Path(r"D:\Games\CGSMPS\Conflict Global Terror")
OUT = ROOT / "staging" / "Phase10B" / "companions"
ZIG = os.environ.get("ZIG", "zig")
FLAGS = [ZIG, "cc", "-target", "x86-windows-gnu", "-march=pentium4", "-std=c11",
         "-DCGS_SQUAD_SIZE", "-O2", "-Wall", "-Wextra", "-Werror", "-s"]
MODULES = [
    ("CycleSix", "control.c", "test.c", "CGSControlSix.asi"),
    ("DogTag", "hud_atlas.c", "test_atlas.c", "CGSHudAtlas.asi"),
    ("OrdersSix", "orders.c", "test.c", "CGSAdvanceFour.asi"),
]


def run(*args, cwd):
    subprocess.run(args, check=True, cwd=cwd)


def main():
    OUT.mkdir(parents=True, exist_ok=True)
    if any((OUT / name).exists() for *_, name in MODULES):
        raise FileExistsError("Keep existing support builds separate")
    with tempfile.TemporaryDirectory(prefix="CGSSupport-") as tmp:
        work = Path(tmp)
        for folder, entry, test, name in MODULES:
            directory = work / folder
            directory.mkdir()
            source = ROOT / "tests" / folder
            extra = ["-municode"] if folder == "DogTag" else []
            args = [GAME / "ConflictGlobal.exe"] if extra else []
            run(*FLAGS, source / test, *extra, "-lbcrypt", "-luser32", "-o", "test.exe", cwd=directory)
            run(directory / "test.exe", *args, cwd=directory)
            if folder == "CycleSix":
                run(*FLAGS, source / "test_queue.c", "-lbcrypt", "-luser32", "-o", "queue.exe", cwd=directory)
                run(directory / "queue.exe", cwd=directory)
            run(*FLAGS, "-shared", source / entry, "-lbcrypt", "-luser32", "-o", work / name, cwd=directory)
        for *_, name in MODULES:
            with (OUT / name).open("xb") as dest:
                dest.write((work / name).read_bytes())
            print("Staged", name)


if __name__ == "__main__":
    main()

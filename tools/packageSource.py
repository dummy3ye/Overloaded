#!/usr/bin/env python3
"""Creates dist/Overloaded.zip and dist/Overloaded.tar.gz from the repository.

Usage: python3 tools/packageSource.py [--out DIR]
"""
import argparse
import tarfile
import zipfile
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
EXCLUDED_DIRS = {"build", "dist", ".git", ".cache", "__pycache__", ".vscode", ".idea"}
ARCHIVE_ROOT = "Overloaded"


def collectFiles():
    for path in sorted(ROOT.rglob("*")):
        relative = path.relative_to(ROOT)
        if any(part in EXCLUDED_DIRS for part in relative.parts):
            continue
        if path.is_file():
            yield path, relative


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--out", default=str(ROOT / "dist"))
    args = parser.parse_args()

    outDir = Path(args.out)
    outDir.mkdir(parents=True, exist_ok=True)
    files = list(collectFiles())

    zipPath = outDir / "Overloaded.zip"
    with zipfile.ZipFile(zipPath, "w", zipfile.ZIP_DEFLATED) as archive:
        for path, relative in files:
            archive.write(path, f"{ARCHIVE_ROOT}/{relative.as_posix()}")

    tarPath = outDir / "Overloaded.tar.gz"
    with tarfile.open(tarPath, "w:gz") as archive:
        for path, relative in files:
            archive.add(path, f"{ARCHIVE_ROOT}/{relative.as_posix()}")

    print(f"Wrote {zipPath} and {tarPath} ({len(files)} files)")


if __name__ == "__main__":
    main()

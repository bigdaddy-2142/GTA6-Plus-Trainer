#!/usr/bin/env python3
"""Recover the exact, previously bundled MapBlips backend from a local Plus ASI."""
import argparse
import hashlib
from pathlib import Path

EXPECTED = "a39c58b38f7ee7ff72af77feb324efe8163dfc6e54690e095a830d108f86e94d"
SIZE = 4717568

def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("plus_asi", type=Path)
    p.add_argument("output", type=Path, nargs="?", default=Path("backend/MapBlips.asi"))
    a = p.parse_args()
    image = a.plus_asi.read_bytes()
    pos = 0
    while True:
        pos = image.find(b"MZ", pos)
        if pos < 0 or len(image) - pos < SIZE:
            raise SystemExit("Exact embedded backend not found.")
        block = image[pos:pos + SIZE]
        if hashlib.sha256(block).hexdigest() == EXPECTED:
            a.output.parent.mkdir(parents=True, exist_ok=True)
            with a.output.open("xb") as out:
                out.write(block)
            print("Verified backend extracted:", a.output)
            return
        pos += 2

if __name__ == "__main__":
    main()

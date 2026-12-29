#!/usr/bin/env python3
"""Recover the exact guarded backend from an existing Plus release."""
from pathlib import Path
import hashlib, sys
size = 4717568
expected = "a39c58b38f7ee7ff72af77feb324efe8163dfc6e54690e095a830d108f86e94d"
image = Path(sys.argv[1]).read_bytes()
offset = -1
while True:
    offset = image.find(b"MZ", offset+1)
    if offset < 0 or offset+size > len(image):
        raise SystemExit("Exact guarded backend was not found.")
    candidate = image[offset:offset+size]
    if hashlib.sha256(candidate).hexdigest() == expected:
        target = Path(__file__).resolve().parent / "backend" / "MapBlips.asi"
        target.parent.mkdir(exist_ok=True)
        if target.exists() and target.read_bytes() != candidate:
            raise SystemExit("Different backend already exists. Back it up first.")
        target.write_bytes(candidate)
        print("Verified backend extracted:", target)
        break

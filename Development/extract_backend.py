#!/usr/bin/env python3
"""Recover the exact bundled MapBlips backend from the published companion.
This is byte extraction only; no game files or missing code are reconstructed.
"""
import argparse, hashlib, pathlib
ap = argparse.ArgumentParser()
ap.add_argument("companion", type=pathlib.Path)
ap.add_argument("output", type=pathlib.Path, nargs="?", default=pathlib.Path("backend/MapBlips.asi"))
a = ap.parse_args()
data = a.companion.read_bytes()
size = 4717568
expected = "a39c58b38f7ee7ff72af77feb324efe8163dfc6e54690e095a830d108f86e94d"
start = 0
while True:
    pos = data.find(b"MZ", start)
    if pos < 0 or pos + size > len(data):
        raise SystemExit("Exact guarded backend not found in this companion.")
    candidate = data[pos:pos+size]
    if hashlib.sha256(candidate).hexdigest() == expected:
        break
    start = pos+2
a.output.parent.mkdir(parents=True, exist_ok=True)
if a.output.exists() and a.output.read_bytes() != candidate:
    raise SystemExit("Refusing to overwrite a different file.")
a.output.write_bytes(candidate)
print(f"Verified backend: {a.output} ({size} bytes, SHA-256 {expected})")

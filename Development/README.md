# GTA6 Plus Trainer 1.0.6 v1.3 — Development

Source for the standalone Plus companion. Travers GTA6 Trainer v1.0.6 and the exact older Plus companion are separate dependencies. No original trainer or game binaries are included. VISE-inspired garage workflow is credited in [VISE-LICENSE.txt](VISE-LICENSE.txt).

## Build prerequisites

- 64-bit Linux, Python 3, GCC and GNU binutils (tested toolchain).
- Original Travers trainer v1.0.6 SHA-256: `d783c524e23d2a2e47be58b54e0463ddc371026839c6f43e09e202280d8ce5a7`.
- Prior Plus v1.0.5 V2.2.2 Indoor Sprint companion SHA-256: `e2d35a273d23095d2e1f060836c834b281e81230d01f6007e6fc1ade1236b966`.
- Exact guarded MapBlips backend SHA-256: `a39c58b38f7ee7ff72af77feb324efe8163dfc6e54690e095a830d108f86e94d`. Extract it from your locally obtained v1.2 Plus ASI with `extract_backend.py` and place it at `backend/MapBlips.asi`.

## Regenerate

```bash
python3 generate106.py /path/to/prior-plus.asi /path/to/original-GTA6.dll
python3 extend106.py /path/to/original-GTA6.dll
python3 make_pe.py
```

Output: `GTA6 Plus V1.0.6.asi`. The build regenerates the legacy bridge locally and verifies external input hashes; the source is not standalone without those exact inputs.

## Offline validation

```bash
gcc -O2 -pthread -o test_loader test_loader.c test_resize_shim.s
for i in $(seq 0 21); do
  ./test_loader /path/to/original-GTA6.dll "GTA6 Plus V1.0.6.asi" "$i" backend/MapBlips.asi
done
gcc -O2 -pthread -o test_garage_json test_garage_json.c
./test_garage_json
gcc -O2 -pthread -o test_store test_store.c
./test_store
gcc -O2 -o test_screenshot_capture test_screenshot_capture.c
./test_screenshot_capture
```

See [OFFLINE-TESTS.txt](OFFLINE-TESTS.txt) for all 22 loader modes, garage persistence and drag ordering, screenshot and capture guards, and prior feature regression results. Live game/renderer testing remains necessary.

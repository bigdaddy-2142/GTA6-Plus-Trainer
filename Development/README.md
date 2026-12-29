# GTA6 Plus 1.0.6 v1.2 — Development

This source snapshot includes the companion implementation, build scripts, generated patch metadata, and tests. Original game and trainer binaries are not included. Exact external inputs are required.

## Build (Linux x64, Python 3, GCC and GNU binutils)

Expected SHA-256:
- Original Travers trainer v1.0.6: `d783c524e23d2a2e47be58b54e0463ddc371026839c6f43e09e202280d8ce5a7`
- Prior Plus v1.0.5 V2.2.2 Indoor Sprint: `e2d35a273d23095d2e1f060836c834b281e81230d01f6007e6fc1ade1236b966`
- Guarded MapBlips backend: `a39c58b38f7ee7ff72af77feb324efe8163dfc6e54690e095a830d108f86e94d`

The original MapBlips source is not available; its verified stability patch and tests are included. Extract the matching guarded backend from a v1.2 (or v1.1) release ASI with the included extraction script, or place an existing exact copy at `backend/MapBlips.asi`. From Development:

```bash
python3 extract_backend.py /path/to/GTA6-Plus-1.0.6-v1.2.asi
python3 generate106.py /path/to/prior-plus.asi /path/to/original-trainer.dll
python3 extend106.py /path/to/original-trainer.dll
python3 make_pe.py
gcc -O2 -pthread -o test_loader test_loader.c test_resize_shim.s
for i in $(seq 0 21); do
  ./test_loader /path/to/original-trainer.dll 'GTA6 Plus V1.0.6.asi' "$i" backend/MapBlips.asi || exit 1
done
gcc -O2 -pthread -o test_store test_store.c
./test_store
gcc -O2 -o test_backend test_backend.c
./test_backend backend/MapBlips.asi
```

The new loader is separate from Travers and uses controlled loading of the unmodified original before initialization. Install only the generated Plus ASI, with the original in GTA6PlusOriginal. See the release README. All 22 mocked loader modes and persistence/backend tests passed; no live Windows/Vodka test was performed here.

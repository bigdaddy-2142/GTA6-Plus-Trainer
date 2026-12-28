# GTA6 Plus Trainer 1.0.6 v1.1 — Development

This directory contains the Plus companion C implementation, assembly shims, build tools, patch metadata, and offline tests. The original Travers trainer and the game are not bundled. The guarded MapBlips backend's original source was not available; its verified stability patch and tests are included instead.

## Requirements

- 64-bit Linux, Python 3, GCC 14.2 and GNU binutils 2.44 (tested toolchain).
- Exact vanilla Travers GTA6 Trainer v1.0.6.
- Exact prior GTA6 Plus v1.0.5 V2.2.2 Indoor Sprint companion for legacy bridge/ESP/siren migration.
- Exact guarded MapBlips backend, available embedded in this release's ASI.

| Input | SHA-256 |
| --- | --- |
| Original trainer v1.0.6 | `d783c524e23d2a2e47be58b54e0463ddc371026839c6f43e09e202280d8ce5a7` |
| Prior Plus v1.0.5 companion | `e2d35a273d23095d2e1f060836c834b281e81230d01f6007e6fc1ade1236b966` |
| Guarded MapBlips | `a39c58b38f7ee7ff72af77feb324efe8163dfc6e54690e095a830d108f86e94d` |

## Build

From Development/, supply absolute paths to the two external trainer inputs. Extract the backend from the 1.0.6 v1.1 release ASI, or place an existing exact guarded MapBlips image in backend/MapBlips.asi. The extraction tool verifies the backend hash.

```bash
python3 extract_backend.py /path/to/GTA6-Plus-1.0.6-v1.1.asi
python3 generate106.py /path/to/prior-plus.asi /path/to/original-trainer.dll
python3 extend106.py /path/to/original-trainer.dll
python3 make_pe.py
```

Install only the resulting `GTA6 Plus V1.0.6.asi`. The earlier PE merge is not used. The regular Plus bootstrap loads first; the exact embedded backend is verified and loaded using Windows LoadLibrary after the trainer is active.

The stability patch can also be built from the exact prior V2 cleanup image using patch_backend.py and the packaged assembly/LD script. See its checked input SHA-256; the original MapBlips source is not included.

## Offline regression tests

```bash
gcc -O2 -o test_loader test_loader.c test_resize_shim.s
for n in 0 1 2 3 4 5 6 7 8; do
  ./test_loader /path/to/original-trainer.dll 'GTA6 Plus V1.0.6.asi' "$n" backend/MapBlips.asi || exit 1
done
gcc -O2 -o test_backend test_backend.c
./test_backend backend/MapBlips.asi
gcc -O2 -pthread -o test_store test_store.c
./test_store
```

All offline tests passed on the released build. See [OFFLINE-TESTS.txt](OFFLINE-TESTS.txt). These tests mock the Windows and game APIs, not live in-game validation.

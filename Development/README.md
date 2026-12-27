# GTA6 Plus Trainer 1.0.6 v1.0 — Development

These are the Plus companion's C implementation, assembly shims, Python build tools, generated patch metadata, and offline tests. The original trainer and all game files are separate dependencies. The source snapshot does not contain third-party binaries, the previous Plus executable, or generated payload bytes.

## Build prerequisites

- 64-bit Linux, Python 3, GCC 14.2 and GNU binutils 2.44 (the tested toolchain).
- A locally obtained, exact Travers GTA6 Trainer v1.0.6 binary; obtain the original trainer via the linked project README.
- The exact prior Plus v1.0.5 V2.2.2 Indoor Sprint companion, needed for the legacy bridge and ESP/siren migration.
- Optional matching MapBlips backend for backend-specific regression tests.

The build scripts verify the exact input SHA-256 values before regeneration:

| Input | SHA-256 |
| --- | --- |
| Original trainer v1.0.6 | `d783c524e23d2a2e47be58b54e0463ddc371026839c6f43e09e202280d8ce5a7` |
| Prior Plus v1.0.5 companion | `e2d35a273d23095d2e1f060836c834b281e81230d01f6007e6fc1ade1236b966` |

## Regenerate and build

From this directory, run the following with absolute paths to your local input files:

```bash
python3 generate106.py /path/to/prior-plus.asi /path/to/original-trainer.dll
python3 extend106.py /path/to/original-trainer.dll
python3 make_pe.py
```

The output is `GTA6 Plus V1.0.6.asi`. The release copy is named `GTA6-Plus-1.0.6-v1.0.asi`. The build produces the legacy bridge payload locally; this repository is not a standalone build without those exact inputs. The generated patch metadata is published for transparency.

## Offline regression tests

```bash
gcc -O2 -o test_loader test_loader.c test_resize_shim.s
./test_loader /path/to/original-trainer.dll "GTA6 Plus V1.0.6.asi" 0 /path/to/MapBlips.asi
./test_loader /path/to/original-trainer.dll "GTA6 Plus V1.0.6.asi" 1
./test_loader /path/to/original-trainer.dll "GTA6 Plus V1.0.6.asi" 2
./test_loader /path/to/original-trainer.dll "GTA6 Plus V1.0.6.asi" 3
```

All four modes passed against the rebuilt 1.0.6 v1.0 companion. The startup log identifies the Silent Refills build. Silent automatic knife and basketball grants use the original equipment queue, and manual Give notifications remain enabled. The existing neon Plus icon remains part of the UI. The icon-layout hotfix reserves the actual native widget origin and centers each icon using its allocated rectangle. Regression tests invoke the original native rectangle allocator, including nonzero indentation and different heights. See [OFFLINE-TESTS.txt](OFFLINE-TESTS.txt) for the results. These tests use mocked interfaces, not a live Windows game session.

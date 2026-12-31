# GTA6 Plus Trainer 1.0.6 v1.4 — Development

These are the Plus companion's C implementation, assembly shims, Python build tools, generated patch metadata, and offline tests. The original trainer and all game files are separate dependencies. The source snapshot does not contain third-party binaries, the previous Plus executable, or generated payload bytes.

## Build prerequisites

- 64-bit Linux, Python 3, GCC 14.2 and GNU binutils 2.44 (the tested toolchain).
- A locally obtained, exact Travers GTA6 Trainer v1.0.6 binary; obtain the original trainer via the linked project README.
- The exact prior Plus v1.0.5 V2.2.2 Indoor Sprint companion, needed for the legacy bridge and ESP/siren migration.
- Exact guarded MapBlips backend (required by the build): SHA-256 `a39c58b38f7ee7ff72af77feb324efe8163dfc6e54690e095a830d108f86e94d`. Extract it from your locally obtained v1.2 or later Plus ASI with `python3 extract_backend.py /path/to/Plus.asi`. This verifies the embedded backend and writes `backend/MapBlips.asi` without overwriting an existing file.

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

The output is `GTA6 Plus V1.0.6.asi`. The release copy is named `GTA6-Plus-Trainer-1.0.6-v1.4.asi`. The build produces the legacy bridge payload locally; this repository is not a standalone build without those exact inputs. The generated patch metadata is published for transparency.

## Release-blocking mouse capture checks

Run `./check_release.sh /absolute/path/original-trainer.dll /absolute/path/candidate.asi /absolute/path/MapBlips.asi` for every candidate. All 22 offline loader modes and the actual relocated raw-input/menu-message regression must pass. See [RELEASE-CHECKLIST.md](RELEASE-CHECKLIST.md) for the mandatory live game checks and input capture requirements. Live Native and Legacy renderer validation is still pending for this test candidate.

The Plus layer adds no global Windows hooks. It extends the original trainer's window-message filter after GUI delivery and the original raw-input handlers, without any game PAD look suppression. The dedicated Vodka/Larp mouse sink is additionally filtered on its verified same-process message-only raw-input thread (with a window-procedure fallback), after its registration and identity are verified; controller/PAD suppression has been removed entirely. Its persistent input option is unchanged.

All offline results for this release are in [OFFLINE-TESTS.txt](OFFLINE-TESTS.txt). The VISE-derived garage workflow is credited in [VISE-LICENSE.txt](VISE-LICENSE.txt).

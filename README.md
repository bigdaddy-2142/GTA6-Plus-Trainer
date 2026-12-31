![GTA6 Plus Trainer v1.0.6 — Travers GTA6 Trainer required](banner.jpg)

**Required:** [Download Travers GTA6 Trainer — original trainer page](https://www.unknowncheats.me/forum/grand-theft-auto-vi/784706-gta-vi-pc-internal-trainer.html)

# GTA6 Plus Trainer

**Current release: 1.0.6 v1.4 — Plus Enhanced, Compact Garage & Mouse Capture.**

GTA6 Plus extends Travers GTA6 Trainer v1.0.6 with new options, menu organization, and expanded customization while retaining the original trainer's features.

**Travers GTA6 Trainer v1.0.6 and ViceHook are required.** The original trainer and game files are not included.

## Downloads

Download the [latest release](https://github.com/bigdaddy-2142/GTA6-Plus-Trainer/releases/latest). The complete ZIP is recommended: it contains one Plus ASI (MapBlips is bundled automatically), installation instructions, offline test results and garage recovery tooling. The standalone ASI is the same binary. The dedicated source ZIP and [Development directory](Development/README.md) contain source files, build instructions and offline tests; exact external inputs are required to build.

## What's new in 1.0.6 v1.4

- **Saved Vehicles:** one full-width Saved vehicle garage with two compact interior columns and Plus emblems on all eight controls; the 100-slot live list gets more space. Very narrow menus stack controls inside the same section.
- **Rename Vehicle:** rename the selected occupied slot using the existing vehicle name field without changing its modifications. Clone Nearest Vehicle and Save Nearest Vehicle use the nearby vehicle selector and existing preset restore workflow. Removed the duplicate Saved cars group from Vehicles.
- **Plus / Vice City** theme in the native theme dropdown (the default for fresh settings). Existing theme choices remain available.
- **GTA VI [Plus emblem] Plus Enhanced** header and hover credit: Made by Travers. Enhanced by Bigdaddy2142.
- **Mouse-only capture:** on by default; existing saved settings respected. The physical mouse is captured when the menu is open, without suppressing controller/PAD camera movement or keyboard input. Live verification is still required.
- **Stay Clean** under Player > Clean and dirty. Restored the original Force Everyone Out; the experimental Eject Everyone Nearby override is removed.
- All 22 offline loader modes passed, along with mouse-only capture, controller isolation, garage layout/emblems, rename persistence, and prior regression checks. See [release checklist](Development/RELEASE-CHECKLIST.md) for live-game tests.

## What's new in 1.0.6 v1.3

- **Saved Vehicles** page immediately after Spawner. Up to 100 saved slots, custom names, live scrollable list, click-and-drag ordering, save/spawn/delete, and an optional Spawn Inside toggle.
- Preset-first vehicle restoration adapted from VISE 1.2.2 to preserve modifications, Livery (2) masks (including Stock/full livery), window tint, wheel settings and other appearance details while avoiding slow visible part-by-part changes. Tracker cleanup is included.
- Compact garage controls, more room for the car list, slightly larger car names and theme-aware selection, hover and drag highlights.
- Per-slot JSON snapshots, persistent garage store and recovery utility. Legacy slots migrate when the expanded store is absent.
- **Config > Profiles > Input > Capture mouse input:** enabled by default, persisted across sessions; closing the trainer or disabling capture releases the Plus mouse filter.
- **Config > Profiles > Screenshots:** optional screenshot capture with selectable Print Screen or F1–F12 hotkey.
- Retains v1.2's Vodka Continued Native loader compatibility and earlier Plus features.

## Plus features

- **Custom MapBlips:** enemy-only tracking by default. All people and all vehicles are optional, with stability warnings; range and icon appearance remain configurable. The guarded backend caps scans and markers to reduce risk.
- **Directional police lights:** adjustable environmental red/blue emergency lighting.
- **ESP opacity:** independent World ESP marker and label opacity, plus opacity controls for regular ESP color groups.
- **Extended vehicle tuning:** wheel size, ride height, tire width, wheel offset, camber, tire profile, lift kit and restoration.
- **Favorites:** star frequently used options and access them in a dedicated tab.
- **Money page:** centralized money, banking, robbery, loot and economy options.
- **Unlimited Parachutes:** replaces used parachutes if you initially have one.
- **Unlimited Knives:** replaces the last held melee knife after it is thrown without automatic Give Equipment success notifications.
- **Unlimited Basketballs:** gives a basketball when enabled, then silently replaces consumed basketballs. Manual Give notifications remain enabled.
- **Body Shape:** Jason/Lucia selector with independent profiles.
- **Vehicle Bounce:** adjustable bounce intensity with the compatible bundled MapBlips backend.
- **Menu customization:** adjustable opacity, text shadow, screen position and resize support.
- **Plus emblem:** cyan-and-pink diamond identifies Plus-added options.

## Vodka Continued compatibility (introduced in v1.2)

- Controlled pre-initialization loading for Vodka Continued 1.1.4's Native renderer.
- Plus remains a separate ASI; the original Travers binary stays unchanged on disk.
- Supports either `GTA6.asi` or `GTA6.dll` in the `GTA6PlusOriginal` subfolder. Only one may be present.
- Eliminates the previous thread-opening and suspension requirement for attachment.
- Retains bundled guarded MapBlips, single `gta6plus.bin` settings store, settings migration, Body Shape profiles, and other Plus features.

## Installation

1. Close the game and launcher. Back up your settings, saves and any saved-vehicle files.
2. Install ViceHook and obtain the **unmodified** Travers GTA6 Trainer v1.0.6.
3. Remove older Plus ASIs and standalone `MapBlips.asi` from the active plugin folder. Copy the ZIP's `plugins` contents into the active plugin directory.
4. **Move** the original Travers trainer into `GTA6PlusOriginal` beside the Plus ASI. It may be named `GTA6.asi` or `GTA6.dll` (one only). Do not leave another copy in an auto-load folder. If the loader scans subfolders for ASIs, use the DLL extension instead.
5. Keep `gta6plus.bin` beside Plus, if present; existing valid legacy settings are automatically migrated with backups. Preserve `garage.ini` and the entire saved-vehicle folder if present.
6. Launch the game and open the trainer normally.

```text
plugins/
  GTA6 Plus V1.0.6.asi
  gta6plus.bin (created when needed; retain if present)
  GTA6PlusOriginal/
    GTA6.asi (or GTA6.dll, NOT both)
```

No setup utility, separate MapBlips ASI, or modification to the original trainer file is required. Keep a backup of original trainer data/configuration; if it uses module-relative paths, its data may need to follow the original. The game's loader must not preload another original before Plus. MapBlips' versioned runtime DLL cache is created in Windows TEMP; if it fails, the other Plus options remain active.

## Compatibility and support

This build checks the exact vanilla v1.0.6 trainer before applying Plus changes in memory. All 22 offline loader regression modes, settings migration, guarded backend, garage persistence, input capture and screenshot worker checks passed. **Live Windows/Vodka Native and Legacy gameplay has not been verified in the build environment**, and stability improvements are not guaranteed. Screenshot capture may depend on display mode; try borderless/windowed if needed. Back up saves before experimenting with inventory or vehicle changes.

If you encounter a crash or missing feature, open an [issue](https://github.com/bigdaddy-2142/GTA6-Plus-Trainer/issues) with the affected option, steps to reproduce, trainer version, launcher version, and relevant `GTA6 Plus.log` and launcher/ViceHook log excerpts. Remove personal paths and private information before posting logs.

## Credits

- **Travers** — original GTA6 Trainer, required separately.
- **VISE / letilav0** — preset-first vehicle workflow adapted from VISE 1.2.2 (MIT). [License notice](Development/VISE-LICENSE.txt).
- **GTA6 Plus** — additional trainer features, menu organization and neon Plus identity.

This is an unofficial companion mod; it is not affiliated with Rockstar Games or the original trainer author.

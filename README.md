![GTA6 Plus Trainer v1.0.6 — Travers GTA6 Trainer required](banner.jpg)

**Required:** [Download Travers GTA6 Trainer — original trainer page](https://www.unknowncheats.me/forum/grand-theft-auto-vi/784706-gta-vi-pc-internal-trainer.html)

# GTA6 Plus Trainer

**Current release: 1.0.6 v1.1 (Consolidated).**

GTA6 Plus extends Travers GTA6 Trainer v1.0.6 with new options, menu organization, and expanded customization while retaining the original trainer's features.

**Travers GTA6 Trainer v1.0.6 and ViceHook are required.** The original trainer and game files are not included.

## Downloads

Download the [latest release](../../releases/latest). The complete package contains one Plus ASI (MapBlips is bundled automatically). The standalone ASI is the same binary. The dedicated source ZIP and [Development directory](Development/README.md) contain source files, build instructions, and offline tests; exact external inputs are required to build.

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

## What's new in 1.0.6 v1.1

- Single installed ASI with a verified embedded MapBlips backend, loaded after Plus successfully attaches; the failed PE-merge approach was removed.
- Single `gta6plus.bin` storage file for Favorites and Body Shape, with automatic migration of existing valid legacy files and backups.
- Safer enemy-only MapBlips defaults, throttled coordinate updates and bounded tracking. Broad tracking is optional and may increase stuttering or instability.
- Jason/Lucia Body Shape editing.

## Installation

1. Completely exit the game and launcher. Back up trainer settings and saves.
2. Install the unmodified Travers GTA6 Trainer v1.0.6 and ViceHook using the existing loader.
3. Remove older Plus ASIs **and the standalone MapBlips.asi**. Copy the new single ASI in the release ZIP's plugins folder to the active plugin directory.
4. Keep existing BIN files in place. Valid legacy settings are automatically migrated, with backups.
5. Launch the game and use your existing trainer menu key.

MapBlips' versioned runtime DLL cache is created in the Windows TEMP directory, not the plugin folder. If it fails to load, the remaining Plus options stay active. No separate MapBlips installation is necessary.

## Compatibility and support

This build checks the exact vanilla v1.0.6 trainer before patching and does not rewrite it on disk. Offline regression, settings migration and guarded backend tests passed; **live Windows game testing is still needed**, and stability improvements are not guaranteed. Back up saves before experimenting with inventory or vehicle changes.

If you encounter a crash or missing feature, open an [issue](../../issues) with the affected option, steps to reproduce, trainer version, launcher version, and relevant `GTA6 Plus.log` and launcher/ViceHook log excerpts. Remove personal paths and private information before posting logs.

## Credits

- **Travers** — original GTA6 Trainer, required separately.
- **GTA6 Plus** — additional trainer features, menu organization and neon Plus identity.

This is an unofficial companion mod; it is not affiliated with Rockstar Games or the original trainer author.

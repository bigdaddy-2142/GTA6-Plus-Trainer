![GTA6 Plus Trainer v1.0.6 — Travers GTA6 Trainer required](banner.jpg)

**Required:** [Download Travers GTA6 Trainer — original trainer page](https://www.unknowncheats.me/forum/grand-theft-auto-vi/784706-gta-vi-pc-internal-trainer.html)

# GTA6 Plus Trainer

**Current release: 1.0.6 v1.0 (Silent Refills).**

**GTA6 Plus** is an extension for **Travers GTA6 Trainer v1.0.6**. It adds new options, improves menu organization, and expands customization while retaining the original trainer's features.

> **Travers GTA6 Trainer v1.0.6 is required.** GTA6 Plus is a companion ASI, not a standalone trainer. It does not include the original trainer or game files.

## Downloads

Download the complete Plus package from the [Releases page](https://github.com/bigdaddy-2142/GTA6-Plus-Trainer/releases/latest). The ZIP includes both the Plus companion ASI and compatible `MapBlips.asi`.

Browse the [source files and build instructions](Development/README.md) in the Development directory, or download the dedicated source ZIP from the release assets. Building from source requires the exact external inputs listed in the development guide.

## Plus features

- **Custom MapBlips:** vehicle and pedestrian icons with configurable categories, appearance, range and style (compatible MapBlips backend included in the release ZIP).
- **Directional police lights:** adjustable environmental red/blue emergency lighting.
- **ESP opacity:** independent World ESP marker and label opacity, plus opacity controls for regular ESP color groups.
- **Extended vehicle tuning:** wheel size, ride height, tire width, wheel offset, camber, tire profile, lift kit and tuning restoration.
- **Favorites:** star frequently used options and access them in a dedicated tab; favorites persist across sessions.
- **Money page:** centralized money, banking, robbery, loot and economy options.
- **Unlimited Parachutes:** replaces used parachutes if you initially have one.
- **Unlimited Knives:** replaces the last held melee knife after it is thrown, without automatic Give Equipment success notifications.
- **Unlimited Basketballs:** gives a basketball when enabled if one is not already carried, then silently replaces thrown basketballs. Manual Give Equipment notifications remain enabled.
- **Vehicle Bounce:** adjustable bounce intensity with the compatible MapBlips backend.
- **Menu customization:** adjustable opacity, text shadow, screen position and resize support.
- **New Plus emblem:** the neon cyan-and-pink diamond identifies Plus-added options, including the extended tuning controls.

## Installation

1. Fully exit your game and launcher, and back up your trainer configuration and saves.
2. Install the unmodified **Travers GTA6 Trainer v1.0.6** using your existing ASI/DLL loader.
3. Remove older Plus companions. Extract the release ZIP and copy both ASI files from the `plugins` folder into the same active plugin directory as your original trainer.
4. Back up and replace any older `MapBlips.asi` with the bundled compatible version. Do not load duplicate copies. MapBlips is required for Custom MapBlips and Vehicle Bounce; users who already have the matching backend can use the standalone Plus ASI instead.
5. Launch the game and open the trainer with your existing menu binding (Home by default for the Plus setup).

## Compatibility and support

This build targets the exact vanilla v1.0.6 trainer; it checks the original binary before applying its companion patches. No original trainer file is rewritten on disk.

All four offline regression modes passed. Live in-game verification is still needed for basketballs and some native inventory, tuning and visual behaviors. Back up saves before experimenting with inventory or vehicle changes.

If you encounter a crash or missing option, open an [issue](https://github.com/bigdaddy-2142/GTA6-Plus-Trainer/issues) with the affected option, steps to reproduce, trainer version, launcher version, and relevant `GTA6 Plus.log` excerpts. Remove personal paths or other private information before posting logs.

## Credits

- **Travers** — original GTA6 Trainer, required separately.
- **GTA6 Plus** — additional trainer features, menu organization and neon Plus identity.

This is an unofficial companion mod; it is not affiliated with Rockstar Games or the original trainer author.


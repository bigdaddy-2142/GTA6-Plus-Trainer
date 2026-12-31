# GTA6 Plus release gate — input capture (priority 0)

Mouse input has repeatedly regressed after unrelated UI changes. This check is mandatory for **every build**, including title changes, themes, saved-vehicle changes and seemingly unrelated gameplay features. Do not publish a new GitHub release as verified until both offline tests and the live-game check pass.

## Offline (mandatory on every build)

Run `check_release.sh` with the exact original trainer, candidate Plus ASI and matching backend. It fails if a loader mode fails or if the raw-input or title regression test is missing from the test output.

- Confirm the original trainer remains separate; all native call sites are checked against the supported version.
- Exercise the actual relocated GetRawInputData and GetRawInputBuffer handlers with menu open/closed and capture On/Off; verify mouse motion, wheel and buttons are neutralized only when necessary. Keyboard/HID packets, size requests, errors and teardown pass through.
- Exercise the existing window-message filter after the GUI receives input; block only mouse messages for Plus when enabled and open. Keyboard/character messages are delegated to the original trainer.
- Verify the dedicated launcher mouse sink is discovered from its same-process message-only Raw Input registration. Never invoke PAD or player-control natives to suppress the mouse. Verify both the scoped WH_GETMESSAGE (removed messages only) and window-procedure fallback, raw sink interception, keyboard/HID passthrough, closing/Off/teardown, unrelated-window refusals and recreation.
- Confirm the same persistent Config > Profiles > Input > Capture mouse input key and On default.

## Live game (release blocking; cannot be replaced by mocked tests)

Test with Vodka Continued Native and the supported legacy renderer, the unmodified Travers 1.0.6 trainer, and the candidate Plus extension. Record renderer/launcher version and actual results:

1. Open the trainer with capture On. Move the mouse rapidly over the menu and outside menu bounds; the physical mouse must not turn the camera. Move the controller right stick separately: controller camera movement must still work normally (subject to the original trainer’s independent input settings). Click toggles, sliders, search, and use the mouse wheel and drag a saved vehicle to reorder it.
2. Check GTA6 Plus.log for "[PlusInput] Dedicated Raw Input mouse sink attached" and "[PlusInput] Live dedicated raw mouse input intercepted." If no mouse packets are observed, capture is not verified; obtain the launcher runtime and its log before attempting another fix. Type a multi-character search and vehicle name; test menu toggles and F1–F12, including any configured screenshot hotkey. No new keyboard lag or lost key releases.
3. Close the menu; verify normal mouse look and click controls return immediately. Reopen it and repeat.
4. Set capture Off and verify the Plus layer stops blocking gameplay mouse input (Travers' independent input settings may still restrict it). Toggle On again and verify capture immediately returns.
5. Save the setting, fully restart, and confirm both On and Off persist across restarts. Repeat when on foot, driving, after a mission/load transition, and after controller use.
6. Verify title reads GTA VI [neon Plus emblem] Plus Enhanced, with no overlap and the original native window title/hover retained. Hover credit: Made by Travers. Enhanced by Bigdaddy2142.

If any test fails, **block release**, record the exact failed step, renderer, and log, fix it, then rerun all checks. A build with no live-game evidence is a **test candidate**, not a verified release.


## New feature live checks
- Check Config > Theme defaults to Plus / Vice City, palette and opacity are
  readable, and the Travers preset restores the original colors. Confirm
  theme choice and mouse capture persist across restart.
- Turn Stay Clean on, get dirty/bloody in normal gameplay, verify the effect
  and toggle it off; test after a loading transition.
- In Saved Vehicles select a vacant slot, enter a name, save the nearest
  visibly customized vehicle and spawn it. Check the full livery/mask,
  glass tint, wheels, parts, and tracker absence. Clone the nearest vehicle
  without changing any of the 100 existing records. Exercise Spawn Inside
  both ways and test no-vehicle and busy-restore conditions.
- Confirm duplicate Saved cars group is absent from Vehicles and the live
  garage, list drag/reorder, favorites, screenshots and settings still work.

## Nearest vehicle and preset hotfix live checks
- Confirm Config > Theme > Preset itself includes Plus / Vice City (eighth
  entry). Select a stock theme, then Plus / Vice City; restart and verify
  the last selected theme persists and the native dropdown remains usable.
- From on foot, with a nearby vehicle but native Save this car disabled,
  save to an empty garage slot and clone the closest vehicle. Check both
  actions use the intended vehicle, retain the livery mask, tint and
  tracker exclusion, and clone does not change saved slots. Check
  [PlusGarage] diagnostics for a busy, unreadable or missing vehicle.

## Garage rename and restored original action live checks
- Verify one Saved vehicle garage section spans the entire menu width,
  with four controls per column and only one header and border. The left
  column is Vehicle name, Spawn Inside, Clone Nearest Vehicle, Save
  Nearest Vehicle; the right is Rename Vehicle, Save this car, Spawn the
  saved car, Delete the saved car. Check that each control has exactly one
  Plus emblem with no overlap; favorites remain usable. Narrow menus
  should stack the controls within the same card. The scrolling 100-slot
  list remains immediately below, and drag/reorder still works.
- Select a saved vehicle, type a new name and click Rename. Verify the
  list changes, then restart and verify the name persists in both the
  canonical store and the matching Slot-NN.json. Spawn it and verify all
  parts, livery mask, tint and vehicle settings are unchanged.
- Reject blank names, empty slots, and simultaneous/busy operations.
  Test on foot and in a vehicle, including slot 100.
- Verify the original Force Everyone Out action (stock localization)
  has its original unmodified behavior and no Plus emblem. Verify
  Eject Everyone Nearby is absent. Rename Vehicle must have the Plus emblem.

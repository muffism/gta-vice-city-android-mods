# GTA Vice City on Android with mods

**Heavily modded GTA Vice City (PC) running offline on an Android tablet with Winlator**

A complete, tested walkthrough for turning the original 2002 **GTA: Vice City (PC, v1.0)** into a
modernised, heavily modded version, and then running that same modded game **offline on an Android
tablet** (Samsung Galaxy Tab S8 Ultra, Snapdragon 8 Gen 1 / Adreno 730) with **Winlator**.

Everything here was done with **our own copy of the game from the original CD**. This repo contains
**no game files and no mod files**, only instructions, settings and small helper scripts we wrote.
You need your own legally owned copy of Vice City v1.0, and you download each mod from its author.

> **The one thing that matters most for the tablet:** if the game plays sound but stays frozen on the
> loading screen in Winlator, switch the container's **Vulkan graphics driver from Turnip to Vortek**.
> That was the root cause; see [Tablet: the fix](#3-tablet-winlator-the-fix-that-actually-worked).

---

## Contents

1. [PC modpack](#1-pc-modpack)
2. [Car packs: Vice City Deluxe + 80s pack, switchable](#2-car-packs-vice-city-deluxe--80s-pack-switchable)
3. [Tablet (Winlator): the fix that actually worked](#3-tablet-winlator-the-fix-that-actually-worked)
4. [Everything we tried on the tablet (troubleshooting log)](#4-everything-we-tried-on-the-tablet-troubleshooting-log)
5. [Tools in this repo](#5-tools-in-this-repo)
6. [Driving Winlator over adb](#6-driving-winlator-over-adb-for-remote-testing)

---

## 1. PC modpack

Base: GTA Vice City **v1.0** (`gta-vc.exe`, 3,088,896 bytes, entry point `0x667BF0`). Most mods below
need exactly v1.0. Install the game to a normal folder (not `Program Files`) and run it once vanilla.

| Mod | What it does | Source |
|---|---|---|
| **Widescreen Fix** (ThirteenAG) | Proper widescreen, HUD/menu scaling. Its `d3d8.dll` is also an **ASI loader with built-in d3d8→d3d9** | [WidescreenFixesPack](https://github.com/ThirteenAG/WidescreenFixesPack/releases/tag/gtavc) |
| Widescreen Frontend | HD widescreen menus + loading screens | same release |
| **SilentPatch** | Hundreds of bug/crash fixes, modern Windows support | [CookiePLMonster/SilentPatch](https://github.com/CookiePLMonster/SilentPatch/releases) |
| **SkyGfx** | PS2-style colours, lighting, reflections (needs `rwd3d9.dll` + `neo\` folder) | [aap/skygfx_vc](https://github.com/aap/skygfx_vc/releases) |
| **Project2DFX** | Distant street/car lights + limit adjuster | [ThirteenAG/III.VC.SA.IV.Project2DFX](https://github.com/ThirteenAG/III.VC.SA.IV.Project2DFX/releases/tag/gtavc) |
| **GInput** | Full Xbox/PS controller support, button prompts, console cheat combos on the pad | [Silent's mod page](https://cookieplmonster.github.io/mods/gta-vc) |
| **GrinchTrainer** | In-game trainer menu (Ctrl+T / X+A on pad) | [user-grinch/GrinchTrainer-III-VC-SA](https://github.com/user-grinch/GrinchTrainer-III-VC-SA/releases) |
| **HD Textures Collection v1.1** | Replaces every texture (VRTP 1.5 + Vice Cry + AI upscale), HD HUD/fonts/effects | GamePressure |
| **ViceMips** | Mipmapping so HD textures don't shimmer (required by the HD pack) | [DK22Pac/ViceMips](https://github.com/DK22Pac/ViceMips/releases) |

### Install notes / gotchas we hit

- **Use only ONE ASI loader.** The Widescreen Fix `d3d8.dll` already loads everything in `scripts\`.
  Do *not* also add a `dinput8.dll` loader, or every mod loads twice. SkyGfx's own `d3d8.dll` is not needed either.
- Put all `.asi` + `.ini` in `scripts\`. SkyGfx's `neo\` folder goes in `scripts\neo\`.
- `scripts\global.ini` of the loader: `UseD3D8to9=1` on PC (see [`configs/pc/global.ini`](configs/pc/global.ini)).
- **HD texture pack**: copy only its `models\` and `movies\` contents. Keep the Widescreen Frontend's
  `fronten1.txd` and loading screens (the pack's are 4:3).
- Back up every original file you overwrite (`models\gta3.img`, `gta3.dir`, `*.txd`, `data\maps\*.ipl`).
- **Startup crash `c0000005` even with no mods:** an old `gta_vc.set` in
  `Documents\GTA Vice City User Files\` from a previous install. Rename/delete it; the game recreates it.
- 100% save: any PC 100% save file (`GTAVCsf*.b`) goes in `Documents\GTA Vice City User Files\`.
  [`tablet/install-100-save.bat`](tablet/install-100-save.bat) copies one there without overwriting existing slots.

---

## 2. Car packs: Vice City Deluxe + 80s pack, switchable

Vice City has a fixed set of ~100 vehicle slots, so two car packs can't both be "in" at once. We keep
**both packs inside one `gta3.img`** and switch the index + data files with a launcher.

### Merging cars without rewriting the 2.2 GB img
[`tools/img_patch.py`](tools/img_patch.py) appends `.dff/.txd/.col/.ifp` files to the end of an IMG v1
archive (2048-byte sectors) and repoints the `.dir` entries, so nothing is rewritten:

```
python tools/img_patch.py "<game>\models\gta3.dir" "<folder with car .dff/.txd files>"
```
It keeps a `.dir` backup and records the original `.img` size for undo.

### Vice City Deluxe (from ModDB, "Deluxed v1.1")
That download is a whole modloader pack. We only used its `modloader\vcd\` folder, merged by hand:
- `models\gta3.img\*` → patched into `gta3.img` with `img_patch.py` (419 replaced, 42 added)
- `data\*` (handling.cfg, default.ide, carcols.dat, ...), `TEXT\american.gxt` (real car names),
  `models\coll\*`, `models\generic\*` → copied over
- `models\generic.txd`: Deluxe needs 3 extra textures (`leave`, `top`, `tronco`). Instead of losing the HD
  version we merged them in with [`tools/txd_merge.py`](tools/txd_merge.py)
- Deluxe's extra map areas (rally, motocross, park...) + `NOWHEEL.DFF` added to `data\gta_vc.dat`
  with [`tools/patch_gta_vc_dat.py`](tools/patch_gta_vc_dat.py)
  - **`MODELFILE MODELS\GENERIC\NOWHEEL.DFF` is required** by Deluxe's vehicles. Removing it crashes at `0x579DD2` while loading.

### 80s Atmosphere Vehicles Pack
All `.dff/.txd` patched into the same `gta3.img` with `img_patch.py`.

### Switching
Save each pack's `models\gta3.dir`, `data\`, `TEXT\american.gxt`, `models\coll\`, `models\generic\` into
`_car-packs\deluxe\` and `_car-packs\80s\`, then use [`pc/car-pack-switcher.bat`](pc/car-pack-switcher.bat)
(`car-pack-switcher.bat deluxe` / `80s`) from two desktop shortcuts. Never rebuild/truncate the shared `gta3.img`.

---

## 3. Tablet (Winlator): the fix that actually worked

Device: Galaxy Tab S8 Ultra (SM-X900), Android 16. **Winlator 11.2** (official,
[brunodev85/winlator](https://github.com/brunodev85/winlator)). Copy the whole modded game folder to the
tablet (e.g. `Download/...`) and map it as **D:** in the container.

### Symptom
Menus, save list and loading screen work. After *Load Game* / *New Game*: **sound plays, picture stays frozen
on the loading screen** forever (or an `Unhandled exception` box).

### Root cause
The **Turnip** Vulkan driver. With a completely unmodded game it froze identically; with **Vortek** the same
unmodded game loaded straight into gameplay at ~2x the menu framerate.

### Working container settings
| Setting | Value |
|---|---|
| Graphics driver (Vulkan) | **Vortek** |
| DX wrapper (Direct3D) | **DXVK** (2.4.1 bundled) |
| Screen size | 2960×1848 (native), or custom **2048×1280** (~70%, more FPS). Set the **same** Screen Resolution in the game's Display Setup menu, otherwise the picture looks windowed. Fallback: 1920×1200 |
| Box64 preset | Stability |
| Windows version | Windows XP (Win10 default also fine) |
| Processor affinity | all cores |
| Environment variables | Winlator defaults (no overrides needed) |
| HUD Mode | Simple (FPS), optional FPS counter, top-left |

### Game-side changes for the tablet build
- `scripts\global.ini` → **`UseD3D8to9=0`** ([`configs/tablet/global.ini`](configs/tablet/global.ini)).
  Let DXVK handle Direct3D 8 natively. With the d3d8→d3d9 converter on Vortek the menus render garbled.
- **GrinchTrainer removed:** it crashes on load on this path (`c0000005` inside the trainer), and it needs the
  d3d8→d3d9 converter, which on Vortek draws garbage blocks over menus and gameplay (with or without the trainer).
  So no GrinchTrainer on the tablet. Use the CLEO cheat menu + CheatPad below instead (works with the controller).
- Controller: GInput `ControlsSet=5` (GTA IV-style: LT aim / RT shoot, RT gas / LT brake). Restart the game after editing the ini.
- **SkyGfx removed.** Under Winlator it errors with *"SkyGFX: Couldn't load neo\neo.txd"*.
  ⚠ Winlator's ASI loader also loads `.asi` files from **subfolders**, so a "moved aside" `skygfx.asi` in
  e.g. `_extras\` still loads. Rename it to `.asi.disabled`.
- `vcmp-proxy.dll` (multiplayer) and `rwd3d9.dll` renamed to `.disabled` (not needed).
- **Keep `mss\*.m3d` (Miles 3D audio providers) in place.** Moving them out to debug left the game silent.
- Intro `.mpg` videos moved out. They're black under Winlator anyway (no MPEG decoding), and skipping them is faster.
- HD textures + Deluxe cars + 100% save all work with the settings above (~40 FPS indoors, smooth outdoors).

### Cheats / trainer on the tablet (works): CLEO + Mega CLEO Cheat Menu + touch buttons
GrinchTrainer can't run on the tablet (see above), but a **CLEO script menu** can: it draws with the game's own
text, so no d3d9 overlay is needed.
1. [CLEO for VC](https://github.com/cleolibrary/III.VC.CLEO/releases) v2.2.0: put `VC.CLEO.asi` in `scripts\` (our loader
   only loads from `scripts\`) and the `CLEO\` folder next to `gta-vc.exe`.
2. **Mega CLEO Cheat Menu** v2.5 (DarkHunter, English translation by Birds0And0Games_YT, on LibertyCity):
   `dh_MEGAMENU.cs` → `CLEO\`, `dh_MEGAMENU.fxt` → `CLEO\CLEO_TEXT\`.
   Menu: **N+M** to open, **1-0** to pick, **X** back, **S** exit. Locations, missions, upgrades (invincibility, health &
   armour, infinite ammo, wanted level, money), vehicles, clothes, characters, weapons, time, specials.
3. **Controller (recommended): [`cheatpad/CheatPad.asi`](cheatpad)**, our own small mod (source `cheatpad.c`, built with
   `zig cc -target x86-windows-gnu -shared`). Drop it in `scripts\`.

   | Controller | Does |
   |---|---|
   | **View + RS click** | open the cheat menu |
   | **hold View + D-pad ↓ / ↑** | move through the menu, the selected line turns **yellow** |
   | **release View** | pick the yellow line |
   | **UP** (top line of every menu) | back to the main menu; on the main menu it closes the cheat menu |
   | **View + B** | back one level |
   | **View + Y** | close the menu |
   | quick tap of View | normal camera change (unchanged) |

   How it works: it hooks `XInputGetState` / ordinal 100 (`XInputGetStateEx`, which GInput uses) in `xinput1_3`, so
   it runs on the game thread. While View is held it hides the pad from the game (no camera/replay/weapon switch)
   and writes a copy of the help-box text (`CHud` buffer `0x78C5F8`, source `0x939028`, VC 1.0) with
   `~y~ ... ~w~` around the selected item, plus an `UP` line on top (padded with spaces to one line: `~n~` line breaks hang the game's help box). On release it sends the item's key (1-9, 0, [ or ]). Log: `scripts\CheatPad.log`.
4. Touch alternative: import [`tablet/VC-Cheats-touch-buttons.icp`](tablet/VC-Cheats-touch-buttons.icp) in Winlator
   (*Input Controls → Import Profile*). It adds a slim column on the right edge: MENU (=N+M), 1-9, 0, [, ], BACK, EXIT.
   In game: Winlator menu → *Input Controls* → profile **VC Cheats** → OK. The Xbox controller keeps working alongside.
   (Selection doesn't persist between launches: pick it once per session.)

### Xbox controller layout (GInput `ControlsSet=5`, GTA IV/V style)
| On foot | | In a car | |
|---|---|---|---|
| LT | aim | RT | gas |
| RT | shoot | LT | brake / reverse |
| A | sprint | A | handbrake |
| X | jump | B | shoot (drive-by) |
| B | punch | Y | exit car |
| Y | enter car | D-pad ◀ ▶ | radio station |
| D-pad ◀ ▶ | change weapon | LB / RB | look left / right |
| RB | centre camera | LS click | horn |

Pair the controller over Bluetooth with Android; Winlator passes it to the game (no Input Controls profile needed).
Hold **View** for the CheatPad cheat menu controls above. When the game is running, the Android back swipe opens
Winlator's own side menu (Input Controls, Active Windows, Exit).

### Quick play guide (tablet)
1. Winlator → ▶ on the container → file manager opens on **D:** (the game folder).
2. Double-tap `gta-vc.exe`. Black intro videos? Tap once to skip.
3. **Start Game → Load Game → slot** of your save (we keep a 100% save in slot 4).
4. Cheats: **View + RS** opens the menu → hold **View**, D-pad ↓/↑ to the yellow line → release View. View + B back, View + Y close.

Result: offline, HD, Deluxe cars, controller via GInput, 100% save, cheat menu on the controller. Playable.

---

## 4. Everything we tried on the tablet (troubleshooting log)

All of these were tested while the game was on **Turnip**. None fixed the freeze, but several are still
useful to know.

| Tried | Result |
|---|---|
| Remove SkyGfx (fixes the `neo.txd` error) | Error gone, still froze |
| Disable all mods | Still froze |
| Original textures instead of HD pack | Still froze |
| WineD3D instead of DXVK | Black screen / Winlator crash |
| `UseD3D8to9=0` on Turnip | Winlator crashed (Adreno GL driver SIGSEGV) |
| One CPU core (processor affinity) | Still froze |
| In-game Frame Limiter Off | Still froze |
| DXVK 1.10.3 vs 2.4.1 | Still froze |
| Forcing DXVK via `d3d9.dll` in game folder + `WINEDLLOVERRIDES=d3d9=n,b` | DXVK confirmed active (HUD), still froze |
| Running from the container's `C:` instead of `D:` | Still froze |
| Windows XP / Windows 98 (`AppDefaults`) | Still froze |
| Removing extra Miles 3D audio providers | Still froze |
| **Winlator Cmod v13.1.1** (Proton 9 x86_64/Box64 and arm64ec/FEXCore) | Worse: game hangs before any window appears |
| **Vulkan driver → Vortek** | ✅ **Fixed** |

Diagnostics that helped: Winlator *Settings → Wine debug* + *Save logs to file*
(`Documents/Winlator/logs.txt`), the `DXVK_HUD=fps,drawcalls,submissions` overlay (draw calls stuck at ~27 =
frozen loading screen), `winedbg --command "bt all" <pid>` from a `.bat` inside the container, and the
[GTAMods VC function address list](https://gtamods.com/wiki/Function_Memory_Addresses_(VC)) to map crash
addresses to game functions.

---

## 5. Tools in this repo

| File | Purpose |
|---|---|
| [`tools/img_patch.py`](tools/img_patch.py) | Append/replace files in a GTA III/VC IMG v1 (`.dir` + `.img`) without rewriting the archive |
| [`tools/txd_merge.py`](tools/txd_merge.py) | Copy textures that exist only in one RenderWare `.txd` into another |
| [`tools/txd_names.py`](tools/txd_names.py) | Compare texture names between two `.txd` files |
| [`tools/patch_gta_vc_dat.py`](tools/patch_gta_vc_dat.py) | Add Vice City Deluxe's extra IDE/COL/IPL entries to `data\gta_vc.dat` |
| [`pc/car-pack-switcher.bat`](pc/car-pack-switcher.bat) | Swap between car packs that share one `gta3.img`, then start the game |
| [`tablet/install-100-save.bat`](tablet/install-100-save.bat) | Copy a 100% save into the save folder (slot 4) without overwriting |
| [`configs/`](configs) | ASI loader `global.ini` for PC vs tablet |

Python 3, standard library only. Make backups before patching anything.

---

## 6. Driving Winlator over adb (for remote testing)

Useful if you're testing from a PC:
- Pair with *Wireless debugging* (`adb mdns services` finds the pairing + connect ports), then `adb pair` / `adb connect`.
- Inside the Wine desktop, **taps are mouse clicks at the pointer and drags move the pointer like a trackpad**
  (relative, roughly 1:1). Move with `input swipe`, click with `input tap`, double-click with two quick taps.
- Keyboard: `input text` / `input keyevent` work in focused Wine windows; arrow keys work in the file manager.
- `adb push` files straight into the shared `Download/` folder. In Git Bash set `MSYS_NO_PATHCONV=1`
  or `/sdcard/...` paths get mangled.
- Winlator's own settings (driver, DX wrapper, affinity) are normal Android UI and accept direct taps.

---

## Legal

No game assets, executables, mod files or save files are included. Use your own copy of the game and get
each mod from its original author. Scripts in this repo are MIT licensed.

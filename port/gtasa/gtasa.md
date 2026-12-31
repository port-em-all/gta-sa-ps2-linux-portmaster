## Notes

A build of [reSA-PortMaster](https://github.com/Polarrrris/reSA-PortMaster) (the PortMaster packaging of
[reSA](https://github.com/Polarrrris/reSA), GTA: San Andreas from
[sa_modern](https://github.com/Almamu/sa_modern) with RenderWare replaced by
[librw](https://github.com/aap/librw)) with **OpenGL ES 2.0** in place of Vulkan and a **cheats menu**,
so it runs on handhelds whose GPU driver has no Vulkan 1.3 (PowerVR GE8300, dArkOS, PocketOS, ...). It
needs glibc 2.34 or newer, and SDL2, OpenAL and EGL/GLES2 from the system. Thanks to Almamu and the
sa_modern contributors, aap and the librw contributors, and SilentPatch for fixes.

## Installation

This port ships no game data. Use only a disc dump made from your own legally purchased PS2 disc; piracy is not
supported and no game files or links to them are provided.

1. Put your own American PS2 disc dump into the **`disc/`** folder (`roms/ports/gtasa/disc/`): either the disc
   image itself (`.iso` 4.5 GB or `.chd` about 2.7 GB, SLUS-20946 version 3.00, with any file name), or the
   extracted contents of the disc (`SYSTEM.CNF`, `SLUS_209.46` and the other files directly inside `disc/`).
2. Start "Grand Theft Auto San Andreas" from Ports. No separate conversion step is needed: the launcher detects
   the disc in `disc/` and makes the game's files from it (`gtasa/ps2data`, 5.3 GB) automatically on first start;
   the disc files can be deleted afterwards and later starts go straight to the game. If there is not room for
   both, run `ps2import DISC.iso NEW_FOLDER` of reSA on a Linux PC and copy the folder as `gtasa/ps2data`.

**With the PC version:** instead of step 1, copy the folders `anim`, `audio`, `data`, `models` and `text`, and
the file `stream.ini`, of version 1.0 into `gtasa/` (4.7 GB). `movies` is not needed.

**Updating:** unzip the new package over `roms/ports/` (replace existing files). Keep `gtasa/ps2data/` and
`gtasa/userfiles-ps2/` — they are not in the archive, so saves/settings/favorites stay and no re-import is done
while `ps2data/` is present.

## Cheats menu

The port adds an in-game cheats menu with every cheat of this build (91 entries). The list is grouped by category
(Weapons, Player, Wanted, Weather, Time, Spawn, Vehicle, Peds, World) with category tags, All/Favorites tabs
with counts, ON/OFF toggle pills, favorite diamonds, a scrollbar, a selected-cheat hint and a result banner for
the last action. The menu uses a clean Roboto Medium bitmap font for readability instead of the game's stylised
PS2 fonts.

- **Open / close:** hold **L1 + R1** and press **Select** (or **F10** on a keyboard).
- **Move:** D-pad or left stick (hold to repeat), or Up/Down. **L1 / R1** page up/down, or PgUp/PgDn.
- **Use a cheat:** Cross (or **Enter**). Toggles show an `ON` / `OFF` pill.
- **Favorite:** Triangle (or **F**) adds/removes the selected cheat from Favorites (an amber diamond marks it).
- **List:** L2 / R2, Left / Right (or **Tab**) switches between **All** cheats and **Favorites**.
- **Close:** Circle or Select (or **Esc**).

Buttons are shown as badges along the bottom of the panel. Favorites are saved in
`gtasa/userfiles-ps2/cheats_favorites.txt` (or `userfiles/` with the PC files) and stay across runs. The game
pauses while the menu is open and sees no input until the closing button is let go.

## Volume, brightness, power and rumble on PocketOS

These are PocketOS's own while a port runs (its newer port support: the 1.0.3 line, not 1.0.2 and older).
This port leaves them alone: it draws no volume/brightness bar, does not touch the volume keys, brightness,
power or the battery, never writes PocketOS's `settings.conf`, and never sets the hardware volume or the
backlight itself.

- **Volume / brightness:** PocketOS keeps the levels (they persist after the port exits), draws its own bar
  and updates the audio codec and backlight.
- **Power button and the side switch's "Lock buttons":** PocketOS pauses the whole port with SIGSTOP while
  the screen is off and continues it with SIGCONT. The game limits what one frame may add to its clock to
  100 ms, so after hours of pause the first frame does not leap the game's clock; the sound recovers from
  the ALSA underrun. PocketOS's own sound and screen handling cover the rest.
- **Quit (MENU+START, holding MENU for 2 s, or the battery at 2 %):** PocketOS sends SIGTERM to the port's
  process group, then SIGKILL after 3 s. The game catches SIGTERM, writes its settings (sa.ini / gta_sa.set),
  runs its normal shutdown and exits **0** within about a second (a 2 s alarm inside the port is the
  fallback). The launcher and every helper stay in the port's process group (no setsid), and the launcher
  traps SIGTERM so it does not die before the game has saved.
- **Rumble:** through SDL's `SDL_GameControllerRumble` on the pad PocketOS exposes; the motor is on/off only,
  so PocketOS turns weaker requests into short pulses. This port never writes the motor's GPIO.

## What this build does differently

- **OpenGL ES 2.0 renderer** (RWMBR, as on the Android release of the game), chosen at start-up with
  `GTASA_RENDERER=gles2`. The Vulkan renderer is not linked in.
- With the PS2 disc's files, `PS2ColourTone=1` is set in `sa.ini`: the console's time-cycle colours, glow and
  light (the orange sky), and the console's own environment-map and specular passes over car paint (drawn by
  `PortPipeDrawConsolePass`, the GL ES 2 renderer's implementation of `Ps2RenderPasses`). The full PS2 Graphics
  page (the console's own GS scene passes) is a Vulkan-renderer feature and stays off on this renderer.
- `ps2import` expands the console's paletted textures to 32-bit, which the GL ES 2 renderer reads (it reads
  no D3DFMT_P8 textures; upstream's paletted output crashed the GL ES 2 build on `fonts.txd`).
- RWMBR's D3D9 texture reader (`texcreate.cpp`) handles the PS2 import's mipmapped TXDs. Its loop used to run
  `while (levels != 1)` without decrementing `levels`, so they failed and the opening cutscene's airport
  stewardess (`stew`, 5 levels) showed the black-and-magenta missing-texture checker (purple). It now consumes
  all levels, and since GL ES 2 samples an incomplete mip chain (5 levels down to 8x16, not 1x1) black, it
  uploads the base level and skips the rest unless the chain is complete; she now shows her purple suit and
  yellow hair.
- Intro movies and user-track playback are not built in (no FFmpeg in this package); in-engine cutscenes,
  radio stations and sound effects are the game's own and work.

The default `gtasa/sa.ini.default` is made for small handhelds: 640x480, 30 fps, low effects and draw distance,
64 MB streaming. The first launch copies it to `gtasa/userfiles-ps2/sa.ini` (PS2 files) or
`gtasa/userfiles/sa.ini` (PC files); delete that file to get the defaults back. The first minutes are slower
while the shader cache is built. `gtasa/log.txt` holds the log of the last run.

PocketOS: MENU+START (or holding MENU for 2 s) saves and quits the port; volume, brightness and the power
button are handled by PocketOS while the port runs. On other systems, Select + Start if the CFW maps it.

**Controls on PocketOS:** the launcher remaps the built-in pad to the positional layout, so physical
**A (south) = Cross, B (east) = Circle, X (west) = Square, Y (north) = Triangle** (without it PocketOS's
default layout gives A = Circle, B = Cross, X = Triangle, Y = Square). L1/R1/L2/R2, sticks, D-pad, Select,
Start and MENU are unchanged.

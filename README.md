# Grand Theft Auto: San Andreas (PS2) — PortMaster and Linux x86_64 port, OpenGL ES 2 build

A port of **GTA: San Andreas** built from the PlayStation 2 disc image, for 64-bit ARM handhelds whose GPU driver
has **no Vulkan** (TrimUI Brick Pro / PocketOS, PowerVR GE8300, 1 GB RAM) and for Linux x86_64 desktop PCs.
No game assets or data are included: the player must dump and supply their own legally owned American PS2 disc
(`.iso` or `.chd`, SLUS-20946 v3.00), which is converted on first start to `ps2data/` and can then be deleted.

> **Piracy notice — use your own game disc dump.** We do not support piracy. This repository contains no game
> data, disc images, ROMs or downloads, and we will not help anyone obtain or run pirated copies of the game.
> You must own a legitimate physical copy of the PlayStation 2 disc and dump it yourself (the USA v3.00 disc,
> SLUS-20946, which matches the reSA PS2 importer). Do not download ISO/CHD files from the internet.

Repository: <https://github.com/port-em-all/gta-sa-ps2-linux-portmaster>  
Releases: <https://github.com/port-em-all/gta-sa-ps2-linux-portmaster/releases>

## Releases and where the disc goes

Each package has a **`disc/`** folder. Copy your own PS2 disc dump into it:

- the disc image itself (`.iso` or `.chd`, any name), **or**
- the extracted contents of the disc (`SYSTEM.CNF`, `SLUS_209.46` and the other files/folders directly inside `disc/`).

Then start the game normally — **no manual conversion or preparation step**. On first start the launcher detects
the disc in `disc/`, converts it automatically to `ps2data/` (shows progress in the launcher log; needs about 5.4 GB
free and a few minutes on the Brick Pro), then starts the game. Afterwards the disc files can be deleted and later
starts go straight to the game. On the PortMaster package the `disc/` folder is `roms/ports/gtasa/disc/`; on the PC
package it is `gtasa-pc-x86_64/disc/`.

No game data is included. Only use a dump of your own legally purchased PS2 disc (USA, v3.00, SLUS-20946); piracy
is not supported.

| | |
|---|---|
| **Port archive** | [`dist/gtasa.zip`](dist/gtasa.zip) (PortMaster layout; 5 MB) |
| **PC build (Linux x86_64)** | [`dist/gtasa-pc-x86_64.tar.gz`](dist/gtasa-pc-x86_64.tar.gz) — `gtasa.sh` launcher, `gta_sa`, `ps2import`, `ps2disc`; see [`pc/README.md`](pc/README.md) |
| **Screenshots** | [`screenshots/`](screenshots/) — airport cutscene (stewardess), PS2 orange sky in gameplay, cheats menu, favorites |
| **Port sources** | [`port/`](port/) — `Grand Theft Auto San Andreas.sh`, `gtasa/{gta_sa,ps2import,ps2disc,disc.sh,...}`; PC launcher in [`pc/`](pc/) |
| **Patches vs. upstream** | [`patches/resa-gles2.patch`](patches/resa-gles2.patch) |
| **Build** | [`build/Dockerfile`](build/Dockerfile) (arm64), [`build/Dockerfile.pc`](build/Dockerfile.pc) (x86_64), [`scripts/build.sh`](scripts/build.sh), [`scripts/build-pc.sh`](scripts/build-pc.sh), [`scripts/package.sh`](scripts/package.sh), [`scripts/package-pc.sh`](scripts/package-pc.sh) |

## Behaviour in a PortMaster port (PocketOS)

Volume, brightness, the power button, the battery, the side switch and rumble are **PocketOS's own** while a
port runs (the updated port support installed on the test Brick Pro; 1.0.2 and older do not have it). This
port does not touch them:

- It draws **no volume/brightness bar**, never writes PocketOS's `settings.conf`, and never sets the hardware
  volume (amixer) or the backlight.
- **Pause:** PocketOS's power button / "Lock buttons" sends SIGSTOP to the port's process group and later
  SIGCONT. After the camera has finished and the clock jumped, the game limits what one frame's step may add:
  `CTimer::Update` caps the elapsed time at 100 ms and drops the rest, and `CTimer::GetMillisecondsSinceUpdate`
  does the same (so the timer is not permanently behind and does not run fast to catch up). The hang watchdog
  treats SIGCONT as a pause, not a hang. The sound is OpenAL Soft on ALSA: on resume ALSA's underrun is
  recovered by OpenAL's own `snd_pcm_recover`, the stream goes back to `RUNNING` and audio threads go on.
- **Quit:** PocketOS sends SIGTERM to the port's process group (MENU+START, holding MENU 2 s, or battery at
  2 %), then SIGKILL after 3 s. The game catches SIGTERM/SIGINT, sets its quit flag, saves its settings
  (`FrontEndMenuManager.SaveSettings()`, i.e. `sa.ini` / `gta_sa.set`), runs the normal shutdown and exits
  **0** (about 1 s); a 2 s `alarm()` inside the process is the fallback if a load is in progress. The launcher
  traps SIGTERM, stays alive until the game has exited and returns 0. Nothing in the port uses `setsid`, so
  every helper (`gptokeyb`, the game) is in the port's process group.
- **Rumble:** the game already drives SDL's `SDL_GameControllerRumble` (`PortPadRumble` in `pads_sdl2.cpp` from
  `CPad`'s shake); PocketOS turns weak requests into short pulses of the on/off motor. The port never writes
  the motor GPIO.
- **Memory:** in gameplay the game was measured at ~140 MB RSS (well under PocketOS's 800 MB target).

## Verified on the test device (TrimUI Brick Pro, PocketOS)

- Disc: `Grand Theft Auto - San Andreas.chd` (2.756 GB, 4,517,036,032 bytes logical) verified with
  `chdman verify`; its data SHA-1 `31933aae559944c9189af67d3902a5e5f7a97a43` is the verified redump of
  **GTA San Andreas (USA) v3.00 (SLUS-20946, Greatest Hits / Trilogy)**, the exact disc `reSA` imports.
- First start on the device: `ps2disc` recognises `SLUS_209.46` in the `.chd` directly; `ps2import` converts
  the disc to `gtasa/ps2data` (5.3 GB) in about 6 minutes on the Brick Pro (28 s in the arm64 container).
- Game on the Brick Pro: SDL 2.28.5 `mali` driver, OpenGL ES 3.2 on PowerVR GE8300, RWMBR GL ES 2 renderer
  (no Vulkan loaded), 1024x768. Main menu → New Game → cutscene → Grove Street gameplay; with the PS2 disc's
  `timecyc.dat` and `PS2ColourTone=1` the sky is the console's orange sunset (`screenshots/gameplay.jpg`).
- Cheats menu: opened/closed, hold-to-repeat navigation, pages, toggles `[ON]/[OFF]`, action cheats, favorites,
  All/Favorites filter, saved in `userfiles-ps2/cheats_favorites.txt` (`screenshots/cheats-*.jpg`).
- **Levels:** PocketOS's own port support owns volume/brightness and persists them after the port; this port
  only checks the launcher no longer touches `/mnt/SD1/.pocketos/settings.conf` (its md5 was identical before
  and after a port run) and sets no mixer/backlight control.
- **Pause test:** in gameplay with audio `RUNNING`, SIGSTOP to the port's process group for 20 s, then SIGCONT
  (the signals PocketOS's power button and lock switch send): game clock went `06:44` → `06:48` after ~4 s of
  running — only the normal passage of time, not the 20 s pause; no hang report (`hang-*.txt` count 0); ALSA
  PCM back in `RUNNING`; render, audio and main threads kept running; game responsive.
- **Quit test:** `kill -TERM -<port pgid>` (what MENU+START / hold MENU / empty battery cause): game logged
  `SIGTERM/SIGINT received, saving and exiting`, finished its normal shutdown (`Shutdown pool started/done`),
  Process exited 0 in ~1 s, launcher returned 0 (`port-result`: `exit=0`), tested at the main menu and in
  gameplay.
- **Mipmapped TXDs (the purple/black airport stewardess):** the opening Francis Intl. Airport cutscene now
  renders the flight attendant behind the baggage carousel in her purple suit and yellow hair
  (`screenshots/airport-lady.jpg`; `stew` TXD in `MODELS/CUTSCENE.IMG`, 128x256 with 5 mip levels). The GL ES 2
  renderer's D3D9 reader looped `while (levels != 1)` without decrementing `levels`, so the TXD failed every load
  and MissingAssets drew its black-and-magenta checker (purple). With the loop fixed the TXD loaded but the
  5-level chain isn't complete down to 1x1 (GL ES 2 samples it black), so the reader now uploads the base level
  and skips the rest when the chain is incomplete; she renders correctly.
- **Rumble test:** a small SDL2 program on the device opened `PocketOS-Gamepad` (`has_rumble=1`),
  `SDL_GameControllerRumble(0xFFFF, 0xFFFF, 1200 ms)` held motor GPIO227 continuously on; a weak
  `0x1000, 0x1000, 1500 ms` request produced short pulses (14 ms on / 26 ms off), then the motor stopped.
- **Pad layout fix:** the launcher remaps PocketOS's default `a:b1,b:b0,x:b2,y:b3` line to the positional
  mapping `a:b0,b:b1,x:b3,y:b2`; the runner log shows it, so physical A = Cross, B = Circle, X = Square,
  Y = Triangle (without it A was Circle, B Cross, X Triangle, Y Square).
- **PS2 car passes on GL ES 2:** the console's environment-map and specular passes over car paint are drawn by
  RWMBR now (`renderer/glue/rwmbr_custompipes.cpp`'s `PortPipeDrawConsolePass`, the `PCPIPES` stage-1 shader
  op `EMU_PCSTAGE_CONSOLEPASS` in `RWMBR/SDK/gl2toes2/ImplPCPipes.cpp` and `RWMBR/SDK/rq/es2/RQES2ShaderBuilder.cpp`,
  called from `CustomCarEnvMapPipeline.cpp`'s `Ps2RenderPasses` when `CPs2Picture::UsePs2CarEffects()` is on with
  `PS2ColourTone=1`). Checked in the Linux x86_64 build under Xvfb/llvmpipe: an Infernus at Grove Street draws
  `vehicleenvmap128` and `vehiclespecdot64` passes and the paint shows them; with `PS2ColourTone=0` the PC car
  pipeline is used instead.
- Sound: OpenAL Soft 1.22 opens ALSA `default`, 48 kHz stereo; a wave-writer capture showed the game mixes
  audio (menu/cutscene ≈ -23 dB RMS, quiet on-foot ambience ≈ -54 dB). PocketOS now handles the mute/level
  keys itself, including its own bar and persistence.

## What was done

Upstream [`Polarrrris/reSA`](https://github.com/Polarrrris/reSA) (GTA SA from `Almamu/sa_modern`, RenderWare
replaced by `librw`) and [`Polarrrris/reSA-PortMaster`](https://github.com/Polarrrris/reSA-PortMaster) provide
the PS2 disc import (`ps2import`), the PS2 colour tone and the PortMaster packaging, but that build is
**Vulkan-only** (Vulkan 1.3, glibc 2.38, no GL ES fallback), which the Brick Pro's GE8300 cannot run.

This port builds the same source with the **OpenGL ES 2 renderer** (`-DGTASA_PORT_VULKAN=off
-DGTASA_PORT_RENDERER=gles2`, no `librw-vulkan`) and adds/removes what the target needed:

1. **OpenGL ES 2 car console passes** — `PortPipeDrawConsolePass` in
   `port/linux/renderer/glue/rwmbr_custompipes.cpp` (with the console stage op in the RWMBR GL ES 2 shader
   builder and `ImplPCPipes.cpp`, item 8), replacing the earlier no-op stub (`Ps2ConsolePassNull.cpp`, removed).
   Full PS2 Graphics GS scene passes stay Vulkan-only; `PS2ColourTone`/glow/coronas/haze/light and the PS2
   car passes work on GL ES 2.
2. **`port/linux/tools/ps2import.cpp`** — PS2 4/8-bit paletted textures are expanded to 32-bit BGRA when
   writing PC TXDs, and the `fonts()` fix-up works on 32-bit font textures (RWMBR's GL ES 2 reader reads no
   D3DFMT_P8; upstream's paletted output crashed the GL ES 2 build on `fonts.txd`).
3. **`port/linux/cheats_menu.cpp`** + hooks in `Game.cpp` (`CGame::Process`) and `Main.cpp` (`Idle` /
   `FrontendIdle`) — the cheats menu with all 91 cheats, favorites and filters.
4. **Port pause/quit integration** — `src/Game/Core/Timer.cpp` frame-time clamp (`PORT_MAX_FRAME_MS` 100 ms,
   dropping the gap), `port/linux/platform/osw_linux.cpp` SIGTERM/SIGINT handler (quit, save settings, exit 0,
   2 s SIGALRM fallback, SIGPIPE ignored), `port/linux/platform/hang_watchdog.cpp` SIGCONT resume handling.
5. **Launcher** (`port/Grand Theft Auto San Andreas.sh`) — `GTASA_RENDERER=gles2`, `PS2ColourTone=1` for PS2
   data, PocketOS pad remap, TERM trap, log straight to `log.txt` (no `tee` in the port's process group that
   would break the game's last writes with SIGPIPE on quit), exit 0 for normal/quit exits, no OSD/persistence
   code, no `amixer`, no `settings.conf` writes.
6. **Removed** the earlier port-side OSD and `persist-levels.sh`: PocketOS's updated port support draws the
   bars and persists volume/brightness itself (the `libasound` dependency is gone from the binary).
7. **`port/linux/renderer/RWMBR/SDK/driver/mbr/texcreate.cpp`** — the GL ES 2 renderer's D3D9 texture reader
   handles the mipmapped TXDs the PS2 import writes (the opening cutscene's airport stewardess, `stew`, has 5
   mip levels). Its loop used to run `while (levels != 1)` without ever decrementing `levels`, so TXD 3535
   failed to load and MissingAssets drew its black-and-magenta checker in her place — the purple "first lady
   at the airport". The reader now consumes all of the texture's levels; because GL ES 2 needs a complete mip
   chain to 1x1 and the console textures keep only their first few levels (5 for 128x256, down to 8x16, which
   samples black as an incomplete chain), it uploads the base level only and skips the rest unless the chain
   is complete.
8. **PS2 car passes on GL ES 2** — `PortPipeDrawConsolePass` in `port/linux/renderer/glue/rwmbr_custompipes.cpp`
   (with a new console-pass stage op in `RWMBR/SDK/gl2toes2/ImplPCPipes.cpp`, `emuinternal.h`, `RQShader.h`,
   `rq/es2/RQES2Shader.cpp` and `RQES2ShaderBuilder.cpp`, and `CPs2Picture::UsePs2CarEffects()` in
   `src/Game/Renderer/Ps2Picture.h` / `port/linux/renderer/pipes/CustomCarEnvMapPipeline.cpp`): the console's
   environment-map and specular passes over vehicle paint work on the GL ES 2 renderer when PS2 Colour Tone is
   on (the default with PS2 disc files), without Vulkan. The rest of the PS2 Graphics GS scene passes remain
   Vulkan-only.
9. **Extracted PS2 disc folders** — `ps2import.cpp` and `ps2disc.cpp` accept a folder holding the disc's
   extracted files (`SYSTEM.CNF`, `SLUS_209.46`... lower-case or upper-case names) as well as `.iso`/`.chd`, and
   `disc.sh` finds such a folder next to an image. Both release packages have a `disc/` folder for the player's
   own dump; the launcher converts it automatically on first start (`ps2data/`), with progress shown, then plays.

Build: `build/Dockerfile` + `scripts/build.sh` — arm64 Debian 12 (glibc 2.36, binary needs ≤ 2.34), clang 14 +
lld, OpenAL Soft 1.23.1 built in the image, SDL2/OpenAL from the system, libogg/libvorbis bundled, no FFmpeg
(movies/user tracks skipped). Final binary needs `libSDL2-2.0.so.0`, `libopenal.so.1`, libc/libstdc++/libm and
the bundled `libs/libvorbis*`/`libogg`.

### Cheats menu

- **Open / close:** hold **L1 + R1** and press **Select**; or **F10** (keyboard).
- **Move:** D-pad or left stick (hold to repeat after ~0.45 s, then every 0.1 s); wrap-around. **L1 / R1**
  page (12 rows); keyboard arrows / PgUp / PgDn.
- **Use:** Cross / Enter. Toggles show `[ON]` / `[OFF]`; action cheats show `Applied: ...`.
- **Favorite:** Triangle / `F` adds or removes the selected cheat (amber square marks it). **L2 / R2** or
  `Tab` switches **All** (91) / **Favorites**. Favorites persist in `$GTASA_USER_DIR/cheats_favorites.txt`.
- **Close:** Circle / Select / Esc. The game pauses while open and sees no input until the close button is
  released.

### PS2 effects: what is in, what is missing on GL ES 2

- **In this build (from the PS2 disc):** PS2 map, models, textures, scripts, paths, animations, text/menus,
  HUD, fonts, PS2 menu style and pad prompts; PS2 **time-cycle colour tone** (orange sky, sunsets), **glow**,
  **coronas**, **haze/view distances**, console lighting; **PS2 car passes** — the console's environment-map and
  specular-highlight passes over vehicle paint (on with `PS2ColourTone=1`, the default with the PS2 disc's
  files; the PC car pipeline is used when `PS2ColourTone=0`); PS2 sound effects and radio (PS2 ADPCM).
- **Missing (Vulkan `librw` only):** the **PS2 Graphics** page's GS scene passes — 640x448 scene rendering,
  TV softening, 16-bit dithered frame buffer, PS2 alpha-test depth behaviour, exact console draw distance
  handling, GS colour-filter/heat-haze scene passes (`PS2Graphics=1` is not set; `PS2ColourTone=1` is). Also
  not built: intro movies (MPEG/FFmpeg) and user-track playback.

Known limitations / notes:

- Not played through missions; tested main menu, new game, cutscene, gameplay, cheats menu, pause/resume and
  SIGTERM quit.
- Pause and quit were driven by sending the same signals PocketOS sends (SIGSTOP/SIGCONT/SIGTERM to the port's
  process group) over SSH; the physical power button / MENU+START path itself was not pressed in this run.

## PC build (Linux x86_64)

The same source and patches built natively for Linux x86_64 desktop PCs:

```sh
tar xzf dist/gtasa-pc-x86_64.tar.gz && cd gtasa-pc-x86_64
# put your own PS2 disc image (.iso/.chd, SLUS-20946 v3.00) in this folder, then:
./gtasa.sh
```

Needs glibc 2.34+, SDL2 (`libSDL2-2.0.so.0`) and OpenGL ES 2 drivers;
libogg/libvorbis and OpenAL Soft 1.23.1 are bundled in `libs/`. The launcher makes `ps2data/` from the image on first start (same
`ps2import`/`ps2disc` as the port), keeps saves/settings in `userfiles-ps2/` and logs to `log.txt`.
`GTASA_PORT_WINDOWED=1 ./gtasa.sh` opens a window instead of full screen. See [`pc/README.md`](pc/README.md).

It builds with `build/Dockerfile.pc` (Debian 12 x86_64; runs through amd64 emulation on Apple Silicon):

```sh
docker build --platform linux/amd64 -t resa-pc-build -f build/Dockerfile.pc build
docker run --rm --platform linux/amd64 -v "$PWD:/work" -w /work resa-pc-build ./scripts/build-pc.sh
./scripts/package-pc.sh   # writes dist/gtasa-pc-x86_64/ + dist/gtasa-pc-x86_64.tar.gz
```

Tested from the packaged tarball in the x86_64 Debian 12 container with Xvfb and Mesa `llvmpipe`: the launcher
found the CHD, imported it (progress in the terminal, about 30 s), started the GL ES 2 renderer with the bundled
OpenAL Soft 1.23.1, reached the main menu, New Game and the airport cutscene, and exited 0 on SIGTERM.

## Build and package

```sh
# arm64 Linux environment (Docker on Apple Silicon):
docker build -t resa-gles-build -f build/Dockerfile .
docker run --rm --platform linux/arm64 -v "$PWD:/work" -w /work resa-gles-build ./scripts/build.sh
# (upstream-resa, upstream-resa-portmaster and upstream-portmaster-ports checked out here; gtasamf
#  submodule initialised; patches/resa-gles2.patch applied)

./scripts/package.sh     # writes dist/gtasa.zip + .sha256
```

This repository already contains the modified reSA source in [`upstream-resa/`](upstream-resa/) (with its
`thirdparty/gtasamf` submodule), the disc-tool sources in [`upstream-portmaster-ports/`](upstream-portmaster-ports/)
and the original packaging reference in [`upstream-resa-portmaster/`](upstream-resa-portmaster/).

Upstream commits used: reSA `f04143b` (2026-12-28), reSA-PortMaster `56aadd9` (2026-12-26),
PortMaster-Ports `de07087` (2026-12-28), gtasamf `af93ee4`.

## License

The port's own additions and the included modified sources are licensed under the **GNU General Public License
v3.0 or later** (`GPL-3.0-or-later`); the full licence text is in [`LICENSE`](LICENSE). Third-party libraries
keep their own licences, collected in [`port/gtasa/licenses/`](port/gtasa/licenses/) and
[`pc/licenses/`](pc/licenses/).

GTA: San Andreas is © Rockstar Games and Take-Two Interactive; this project is not affiliated with or endorsed
by them. It ships no game assets or data (no models, textures, audio, scripts or disc images) and requires the
user's own legally obtained PS2 disc dump.

## Credits and licences

- [Almamu/sa_modern](https://github.com/Almamu/sa_modern) and contributors — the game's decompiled source and
  Linux port; [Polarrrris/reSA](https://github.com/Polarrrris/reSA) — librw rendering, PS2 import and PS2
  picture; [Polarrrris/reSA-PortMaster](https://github.com/Polarrrris/reSA-PortMaster) and
  [PortMaster-Ports](https://github.com/Polarrrris/PortMaster-Ports) — PortMaster packaging and disc tools.
- [aap/librw](https://github.com/aap/librw), SilentPatch (CookiePLMonster), libjpeg, zlib, libpng, libogg,
  libvorbis, OpenAL Soft, SDL2; licence texts are in `port/gtasa/licenses/` (and `pc/licenses/` for the PC package).
- GPL-3.0-or-later for the port's own additions (same as reSA). GTA: San Andreas belongs to Rockstar Games
  and Take-Two Interactive; this project is not affiliated with them.

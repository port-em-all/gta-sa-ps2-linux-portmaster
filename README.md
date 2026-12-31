<p align="center">
  <img src="cover.png" alt="GTA: San Andreas — PS2 Edition cover" width="480">
</p>

<h1 align="center">Grand Theft Auto: San Andreas — PlayStation 2 port</h1>

<p align="center">
  <b>OpenGL ES 2 · no Vulkan needed · PortMaster (aarch64) + Linux x86_64</b>
</p>

<p align="center">
  <a href="https://github.com/port-em-all/gta-sa-ps2-linux-portmaster/releases/latest"><img alt="Latest release" src="https://img.shields.io/badge/release-v1.1.1-orange"></a>
  <img alt="License" src="https://img.shields.io/badge/license-GPL--3.0--or--later-blue">
  <img alt="Renderer" src="https://img.shields.io/badge/renderer-OpenGL%20ES%202-2ea44f">
  <img alt="Platforms" src="https://img.shields.io/badge/platforms-PortMaster%20arm64%20%7C%20Linux%20x86__64-informational">
</p>

<p align="center">
  <a href="https://github.com/port-em-all/gta-sa-ps2-linux-portmaster">Source</a> ·
  <a href="https://github.com/port-em-all/gta-sa-ps2-linux-portmaster/releases">Releases</a> ·
  <a href="screenshots/">Screenshots</a> ·
  <a href="pc/README.md">PC build</a> ·
  <a href="LICENSE">License</a>
</p>

A port of **GTA: San Andreas** built from the PlayStation 2 disc image, for 64-bit ARM handhelds whose GPU
driver has **no Vulkan** (TrimUI Brick Pro / PocketOS, PowerVR GE8300, 1 GB RAM) and for Linux x86_64 desktop
PCs. No game assets or data are included: the player dumps their own legally owned American PS2 disc
(SLUS-20946 v3.00) and the launcher converts it automatically on first start, then the game plays directly.

> ### ⚠️ Piracy notice — use your own game disc dump
> We do not support piracy. This repository and its releases contain **no game data, disc images, ROMs or
> downloads**, and we will not help anyone obtain or run pirated copies of the game. You must own a legitimate
> physical copy of the PlayStation 2 disc and dump it yourself (the USA v3.00 disc, **SLUS-20946**, which
> matches the reSA PS2 importer). Do not download ISO/CHD files from the internet.

---

## 📥 Download & play

Releases: **<https://github.com/port-em-all/gta-sa-ps2-linux-portmaster/releases>**

| Package | For | What's inside |
|---|---|---|
| [`gtasa.zip`](dist/gtasa.zip) | PortMaster handhelds (aarch64 Linux) | `Grand Theft Auto San Andreas.sh` + `gtasa/` (`gta_sa`, disc tools, `libs/`, `licenses/`, `disc/`) |
| [`gtasa-pc-x86_64.tar.gz`](dist/gtasa-pc-x86_64.tar.gz) | Linux x86_64 desktop PCs | `gtasa.sh`, `gta_sa`, disc tools, bundled libs (OpenAL Soft 1.23.1, libvorbis/ogg), `disc/`, `licenses/` |

### 1. Copy your disc dump into `disc/`

Each package has a **`disc/`** folder. Put **one** of these inside it:

- the disc image itself: `.iso` or `.chd` (any file name), **or**
- the extracted contents of the disc: `SYSTEM.CNF`, `SLUS_209.46` and the other files/folders directly in `disc/`.

> **PortMaster:** unzip `gtasa.zip` into `/roms/ports/`; the folder is `roms/ports/gtasa/disc/`.
> **PC:** unpack `gtasa-pc-x86_64.tar.gz`; the folder is `gtasa-pc-x86_64/disc/`.

### 2. Start the game — no manual conversion step

- **Handheld:** launch **Grand Theft Auto: San Andreas** from the Ports menu.
- **PC:** run `./gtasa.sh` (or `GTASA_PORT_WINDOWED=1 ./gtasa.sh` for a window).

On first start the launcher finds the disc in `disc/`, converts it automatically to `ps2data/` (progress is
shown in the log / terminal; about **5.4 GB free** needed and a few minutes on the Brick Pro), then starts the
game. Afterwards the disc files can be deleted and later starts go straight to the game.

PC files (v1.0) can also be used instead of a PS2 dump: copy `anim/`, `audio/`, `data/`, `models/`, `text/` and
`stream.ini` into the main PC package folder.

### 🔄 Updating from an older release

Your imported game, saves and settings live outside the files the release replaces, so updating does **not**
re-import the disc:

- **PortMaster handheld:** download the new `gtasa.zip`, unzip it over the same `roms/ports/` folder and replace
  the existing files. Keep `roms/ports/gtasa/ps2data/` (the imported game) and
  `roms/ports/gtasa/userfiles-ps2/` (saves, `sa.ini`, `cheats_favorites.txt`, shader cache) — the archive does not
  contain them, so they stay. Start the game from Ports; it uses the existing `ps2data/` directly.
- **Linux x86_64 PC:** download the new `gtasa-pc-x86_64.tar.gz` and either extract it next to the old folder and
  copy `ps2data/` and `userfiles-ps2/` into the new `gtasa-pc-x86_64/`, or extract it over the old folder
  (`tar xzf gtasa-pc-x86_64.tar.gz`); files not in the archive (`ps2data/`, `userfiles-ps2/`, disc files in
  `disc/`) are left untouched. Run `./gtasa.sh`.

No re-import is needed while `ps2data/` is present; saves, settings and cheats favorites stay compatible. A
fresh install simply follows the two steps above (put the disc in `disc/` and start).

---

## 📸 Screenshots

<table>
  <tr>
    <td align="center" width="50%">
      <img src="screenshots/ps2-car.jpg" alt="PS2 car passes on an Infernus at Grove Street" width="100%">
      <br><sub><b>PS2 car passes</b> — console environment-map &amp; specular sheen on an Infernus</sub>
    </td>
    <td align="center" width="50%">
      <img src="screenshots/gameplay.jpg" alt="Grove Street gameplay with the PS2 orange sky" width="100%">
      <br><sub><b>Grove Street</b> — PS2 time-cycle colour tone (orange sky)</sub>
    </td>
  </tr>
  <tr>
    <td align="center" width="50%">
      <img src="screenshots/airport-lady.jpg" alt="Airport cutscene with the stewardess in purple suit and yellow hair" width="100%">
      <br><sub><b>Airport cutscene</b> — mipmapped PS2 texture fix (purple/black stewardess)</sub>
    </td>
    <td align="center" width="50%">
      <img src="screenshots/cheats-menu.jpg" alt="Cheats menu" width="100%">
      <br><sub><b>Cheats menu</b> — 91 cheats, favorites, All/Favorites filter</sub>
    </td>
  </tr>
  <tr>
    <td align="center" width="50%">
      <img src="screenshots/cheats-favorites-list.jpg" alt="Cheats favorites list" width="100%">
      <br><sub><b>Cheats favorites</b> — saved in <code>cheats_favorites.txt</code></sub>
    </td>
    <td align="center" width="50%">
      <img src="screenshots/device-mainmenu.jpg" alt="Main menu on the TrimUI Brick Pro" width="100%">
      <br><sub><b>On the TrimUI Brick Pro</b> (PocketOS, PowerVR GE8300)</sub>
    </td>
  </tr>
</table>

---

## ✨ Features

- **OpenGL ES 2.0 renderer** (RWMBR, as on the Android release) — runs without Vulkan or `librw-vulkan`.
- **PlayStation 2 disc import** from `.iso`, `.chd` **or an extracted disc folder**; automatic on first launch.
- **PS2 picture** from the console's own files: time-cycle colour tone (orange sky, sunsets), glow, coronas,
  haze/view distances, console lighting, PS2 sound effects and radio (PS2 ADPCM).
- **PS2 car passes on GL ES 2**: the console's environment-map and specular-highlight passes over vehicle
  paint (on with `PS2ColourTone=1`, the default for PS2 disc files; the PC car pipeline is used with
  `PS2ColourTone=0`).
- **Mipmapped PS2 TXD fix** — textures like the airport stewardess's `stew` (5 mip levels) load and render
  correctly on GL ES 2.
- **Cheats menu** with all 91 cheats, favorites and filters — drawn in a clean, readable sans-serif font
  (not the game's stylised PS2 fonts); no keyboard or hex editing needed.
- **PocketOS-ready**: no port-side volume/brightness OSD or persistence; no `settings.conf`, `amixer`,
  backlight or motor GPIO writes; pause/resume and MENU+START quit behave as PocketOS expects.
- **Pause & quit safety**: 100 ms frame-time clamp after resume, SIGTERM saves settings and exits **0** in
  about a second, 2 s alarm fallback.
- **Rumble** through `SDL_GameControllerRumble` (PocketOS turns weak requests into pulses).
- **Low memory**: about 140 MB RSS in gameplay.
- **Linux x86_64 desktop build** with the same patches and bundled OpenAL Soft 1.23.1.

---

## 🎮 Cheats menu

The menu is grouped into categories (Weapons, Player, Wanted, Weather, Time, Spawn, Vehicle, Peds, World) with
category tags, **All / Favorites** tabs and counts, toggle pills (`ON`/`OFF`), a favorite diamond, a scrollbar,
a selected-cheat hint and a result banner for the last action. Text is rendered with a crisp Roboto Medium bitmap
font so it stays readable on small handheld screens.

- **Open / close:** hold **L1 + R1** and press **Select**; or **F10** (keyboard).
- **Move:** D-pad or left stick (hold to repeat after ~0.45 s, then every 0.1 s); wraps around.
  **L1 / R1** page (12 rows); keyboard arrows / PgUp / PgDn.
- **Use:** Cross / Enter. Toggles show a green `ON` / grey `OFF` pill and count in the header; action cheats show
  `Applied: ...` in the result banner.
- **Favorite:** Triangle / `F` adds or removes the selected cheat (amber diamond marks it; the Favorites tab
  shows the count and an explanatory card while empty).
  **L2 / R2**, **Left / Right**, or `Tab` switches **All** (91) / **Favorites**. Favorites persist in
  `$GTASA_USER_DIR/cheats_favorites.txt`.
- **Close:** Circle / Select / Esc. The game pauses while the menu is open and sees no input until the close
  button is released.

Buttons are shown as badges at the bottom of the panel (`D-PAD Move`, `L1/R1 Page`, `CROSS Use`,
`TRIANGLE Favorite`, `L2/R2 Switch list`, `CIRCLE Close`, `F10 Open / Close`).

---

## 🕹 Behaviour in a PortMaster port (PocketOS)

Volume, brightness, the power button, the battery, the side switch and rumble are **PocketOS's own** while a
port runs (the updated port support installed on the test Brick Pro; 1.0.2 and older do not have it). This
port does not touch them:

- It draws **no volume/brightness bar**, never writes PocketOS's `settings.conf`, and never sets the hardware
  volume (`amixer`) or the backlight.
- **Pause:** PocketOS's power button / "Lock buttons" sends `SIGSTOP` to the port's process group and later
  `SIGCONT`. `CTimer::Update` caps the elapsed time at 100 ms and drops the rest (and
  `CTimer::GetMillisecondsSinceUpdate` does the same), so the clock does not leap after a pause and does not
  run fast catching up. The hang watchdog treats `SIGCONT` as a pause, not a hang. Sound is OpenAL Soft on
  ALSA; on resume ALSA's underrun is recovered by OpenAL's `snd_pcm_recover`, the stream returns to `RUNNING`
  and the audio threads continue.
- **Quit:** PocketOS sends `SIGTERM` to the port's process group (MENU+START, holding MENU 2 s, or battery at
  2 %), then `SIGKILL` after 3 s. The game catches `SIGTERM`/`SIGINT`, sets its quit flag, saves its settings
  (`FrontEndMenuManager.SaveSettings()`), runs the normal shutdown and exits **0** (about 1 s); a 2 s `alarm()`
  inside the process is the fallback if a load is in progress. The launcher traps `SIGTERM`, stays alive until
  the game has exited and returns 0. Nothing in the port uses `setsid`, so every helper (`gptokeyb`, the game)
  is in the port's process group.
- **Rumble:** through SDL's `SDL_GameControllerRumble` on the pad PocketOS exposes; the motor is on/off only,
  so PocketOS turns weaker requests into short pulses. This port never writes the motor's GPIO.
- **Memory:** gameplay measured at ~140 MB RSS (well under PocketOS's 800 MB target).

---

## ✅ Verified on the test device (TrimUI Brick Pro, PocketOS)

- **Disc:** `Grand Theft Auto - San Andreas.chd` (2.756 GB, 4,517,036,032 bytes logical) verified with
  `chdman verify`; its data SHA-1 `31933aae559944c9189af67d3902a5e5f7a97a43` is the verified redump of
  **GTA San Andreas (USA) v3.00 (SLUS-20946)**, the exact disc `reSA` imports. Extracted PS2 disc folders are
  accepted too (`ps2disc id` on a folder and a full extracted-folder import in the x86_64 test build).
- **First start:** `ps2disc` recognises `SLUS_209.46` directly in the `.chd`; `ps2import` converts the disc to
  `gtasa/ps2data` (5.3 GB) in about 6 minutes on the Brick Pro (28 s in the arm64 container). The launcher
  then starts the game with no manual step.
- **Game on the Brick Pro:** SDL 2.28.5 `mali` driver, OpenGL ES 3.2 on PowerVR GE8300, RWMBR GL ES 2 renderer
  (no Vulkan loaded), 1024x768. Main menu → New Game → cutscene → Grove Street gameplay; with the PS2 disc's
  `timecyc.dat` and `PS2ColourTone=1` the sky is the console's orange sunset (`screenshots/gameplay.jpg`).
- **Cheats menu:** opened/closed, hold-to-repeat navigation, pages, toggles `[ON]/[OFF]`, action cheats,
  favorites, All/Favorites filter, saved in `userfiles-ps2/cheats_favorites.txt` (`screenshots/cheats-*.jpg`).
- **Mipmapped TXDs (the purple/black airport stewardess):** the opening Francis Intl. Airport cutscene renders
  the flight attendant behind the baggage carousel in her purple suit and yellow hair
  (`screenshots/airport-lady.jpg`; `stew` TXD in `MODELS/CUTSCENE.IMG`, 128x256 with 5 mip levels). The GL ES 2
  D3D9 reader looped `while (levels != 1)` without decrementing `levels`, so the TXD failed and MissingAssets
  drew its black-and-magenta checker (purple). With the loop fixed the TXD loaded but the 5-level chain is not
  complete down to 1x1 (GL ES 2 samples an incomplete chain black), so the reader uploads the base level and
  skips the rest when the chain is incomplete; she renders correctly.
- **PS2 car passes on GL ES 2:** an Infernus at Grove Street draws the console passes
  (`vehicleenvmap128` env map and `vehiclespecdot64` specular, the latter with its reflected-light mask)
  through `PortPipeDrawConsolePass`; the paint shows the console sheen. Verified in the Linux x86_64 build
  under Xvfb/llvmpipe and on the Brick Pro; with `PS2ColourTone=0` the PC car pipeline is used instead.
- **Levels:** PocketOS's own port support owns volume/brightness and persists them after the port; this port
  leaves `/mnt/SD1/.pocketos/settings.conf` untouched (md5 identical before/after a run) and sets no
  mixer/backlight control.
- **Pause test:** in gameplay with audio `RUNNING`, `SIGSTOP` to the port's process group for 20 s, then
  `SIGCONT`: game clock went `06:44` → `06:48` after ~4 s of running — only normal passage of time, not the
  20 s pause; no hang report (`hang-*.txt` count 0); ALSA PCM back in `RUNNING`; render, audio and main
  threads kept running; game responsive.
- **Quit test:** `kill -TERM -<port pgid>` (what MENU+START / hold MENU / empty battery cause): game logged
  `SIGTERM/SIGINT received, saving and exiting`, finished its normal shutdown (`Shutdown pool started/done`),
  exited 0 in ~1 s, launcher returned 0 (`port-result`: `exit=0`), tested at the main menu and in gameplay.
- **Rumble test:** a small SDL2 program on the device opened `PocketOS-Gamepad` (`has_rumble=1`);
  `SDL_GameControllerRumble(0xFFFF, 0xFFFF, 1200 ms)` held motor GPIO227 continuously on; a weak
  `0x1000, 0x1000, 1500 ms` request produced short pulses (14 ms on / 26 ms off), then the motor stopped.
- **Pad layout fix:** the launcher remaps PocketOS's default `a:b1,b:b0,x:b2,y:b3` line to the positional
  mapping `a:b0,b:b1,x:b3,y:b2`, so physical A = Cross, B = Circle, X = Square, Y = Triangle.
- **Sound:** OpenAL Soft 1.22 opens ALSA `default`, 48 kHz stereo; a wave-writer capture showed the game mixes
  audio (menu/cutscene ≈ -23 dB RMS, quiet on-foot ambience ≈ -54 dB).

---

## 🔍 PS2 effects on GL ES 2

- **In this build (from the PS2 disc):** PS2 map, models, textures, scripts, paths, animations, text/menus,
  HUD, fonts, PS2 menu style and pad prompts; PS2 **time-cycle colour tone** (orange sky, sunsets), **glow**,
  **coronas**, **haze/view distances**, console lighting; **PS2 car passes** (environment-map and
  specular-highlight passes over vehicle paint, on with `PS2ColourTone=1`, the default with PS2 disc files);
  PS2 sound effects and radio (PS2 ADPCM).
- **Missing (Vulkan `librw` only):** the **PS2 Graphics** page's GS scene passes — 640x448 scene rendering,
  TV softening, 16-bit dithered frame buffer, PS2 alpha-test depth behaviour, exact console draw distance
  handling, GS colour-filter/heat-haze scene passes (`PS2Graphics=1` is not set; `PS2ColourTone=1` is). Also
  not built: intro movies (MPEG/FFmpeg) and user-track playback.

Known limitations / notes:

- Not played through missions; tested main menu, new game, cutscene, gameplay, cheats menu, pause/resume,
  PS2 car passes and SIGTERM quit.
- Pause and quit were driven by sending the same signals PocketOS sends (SIGSTOP/SIGCONT/SIGTERM to the port's
  process group) over SSH; the physical power button / MENU+START path itself was not pressed in these tests.
- `VisualFXQuality` stays at `0` (Low) in `sa.ini.default`: that is the PS2-style textured shadow path; Medium
  and above enable PC-only stencil/real-time shadows and other PC effects that look wrong on this renderer.

---

## 🛠 PC build (Linux x86_64)

The same source and patches built natively for Linux x86_64 desktop PCs:

```sh
tar xzf dist/gtasa-pc-x86_64.tar.gz && cd gtasa-pc-x86_64
# copy your own PS2 disc dump into disc/ (.iso/.chd, or the extracted disc files), then:
./gtasa.sh
```

Needs glibc 2.34+, SDL2 (`libSDL2-2.0.so.0`) and OpenGL ES 2 drivers. libogg/libvorbis and OpenAL Soft 1.23.1
are bundled in `libs/`. The launcher makes `ps2data/` from the disc on first start (same `ps2import`/`ps2disc`
as the port), keeps saves/settings in `userfiles-ps2/` and logs to `log.txt`.
`GTASA_PORT_WINDOWED=1 ./gtasa.sh` opens a window instead of full screen. See [`pc/README.md`](pc/README.md).

It builds with `build/Dockerfile.pc` (Debian 12 x86_64; runs through amd64 emulation on Apple Silicon):

```sh
docker build --platform linux/amd64 -t resa-pc-build -f build/Dockerfile.pc build
docker run --rm --platform linux/amd64 -v "$PWD:/work" -w /work resa-pc-build ./scripts/build-pc.sh
./scripts/package-pc.sh   # writes dist/gtasa-pc-x86_64.tar.gz + .sha256
```

Tested from the packaged tarball in the x86_64 Debian 12 container with Xvfb and Mesa `llvmpipe`: the launcher
found the CHD (and an extracted disc folder), imported it (progress in the terminal, ~13–30 s), started the GL ES 2
renderer with the bundled OpenAL Soft 1.23.1, reached the main menu, New Game and gameplay, and exited 0 on
SIGTERM.

---

## 🧱 Build and package (PortMaster arm64)

```sh
# arm64 Linux environment (Docker on Apple Silicon):
docker build -t resa-gles-build -f build/Dockerfile .
docker run --rm --platform linux/arm64 -v "$PWD:/work" -w /work resa-gles-build ./scripts/build.sh
./scripts/package.sh     # writes dist/gtasa.zip + .sha256
```

This repository already contains the modified reSA source in [`upstream-resa/`](upstream-resa/) (with its
`thirdparty/gtasamf` submodule), the disc-tool sources in
[`upstream-portmaster-ports/`](upstream-portmaster-ports/) and the original packaging reference in
[`upstream-resa-portmaster/`](upstream-resa-portmaster/). The build trees are already patched with
[`patches/resa-gles2.patch`](patches/resa-gles2.patch); if starting from a clean upstream checkout, apply that
patch first.

Toolchain: arm64 Debian 12 (glibc 2.36, binary needs ≤ 2.34), clang 14 + lld, OpenAL Soft 1.23.1 built in the
image, SDL2/OpenAL from the system, libogg/libvorbis bundled, no FFmpeg (movies/user tracks skipped). The final
binary needs `libSDL2-2.0.so.0`, `libopenal.so.1`, libc/libstdc++/libm and the bundled `libs/libvorbis*`/`libogg`.

Upstream commits used: reSA `f04143b` (2026-12-28), reSA-PortMaster `56aadd9` (2026-12-26),
PortMaster-Ports `de07087` (2026-12-28), gtasamf `af93ee4`.

### What was done vs. upstream

Upstream [`Polarrrris/reSA`](https://github.com/Polarrrris/reSA) (GTA SA from `Almamu/sa_modern`, RenderWare
replaced by `librw`) and [`Polarrrris/reSA-PortMaster`](https://github.com/Polarrrris/reSA-PortMaster) provide
the PS2 disc import (`ps2import`), the PS2 colour tone and the PortMaster packaging, but that build is
**Vulkan-only** (Vulkan 1.3, glibc 2.38, no GL ES fallback), which the Brick Pro's GE8300 cannot run.

This port builds the same source with the **OpenGL ES 2 renderer** (`-DGTASA_PORT_VULKAN=off
-DGTASA_PORT_RENDERER=gles2`, no `librw-vulkan`) and adds/removes what the target needed:

1. **OpenGL ES 2 car console passes** — `PortPipeDrawConsolePass` in
   `port/linux/renderer/glue/rwmbr_custompipes.cpp` (with the console stage op in the RWMBR GL ES 2 shader
   builder and `ImplPCPipes.cpp`), replacing the earlier no-op stub (`Ps2ConsolePassNull.cpp`, removed). Full
   PS2 Graphics GS scene passes stay Vulkan-only; `PS2ColourTone`/glow/coronas/haze/light and the PS2 car
   passes work on GL ES 2.
2. **`port/linux/renderer/RWMBR/SDK/driver/mbr/texcreate.cpp`** — the D3D9 texture reader handles the
   mipmapped TXDs the PS2 import writes (`stew`, the airport stewardess, has 5 mip levels). Its loop used to
   run `while (levels != 1)` without decrementing `levels`, so TXD 3535 failed and MissingAssets drew its
   black-and-magenta checker (purple). The reader now consumes all levels; because GL ES 2 needs a complete
   mip chain to 1x1 and console textures keep only the first few levels (5 for 128x256, down to 8x16, which
   samples black), it uploads the base level only and skips the rest unless the chain is complete.
3. **`port/linux/tools/ps2import.cpp`** — PS2 4/8-bit paletted textures are expanded to 32-bit BGRA when
   writing PC TXDs, and `fonts()` works on 32-bit font textures (RWMBR's GL ES 2 reader reads no D3DFMT_P8;
   upstream's paletted output crashed the GL ES 2 build on `fonts.txd`). Also accepts an extracted disc folder
   as the disc source, as does `ps2disc`; `disc.sh` finds such folders and points to `disc/`.
4. **`port/linux/cheats_menu.cpp`** + hooks in `Game.cpp` and `Main.cpp` — the cheats menu with all 91 cheats,
   favorites and filters, redesigned UI: entries grouped by category with right-aligned tags, All/Favorites tabs
   with counts, amber gradient panel with header band, zebra rows and selected-row accent, favorite diamonds,
   green/grey toggle pills, scrollbar, selected-cheat hint and result banner, empty Favorites card, and
   badge-style button hints; Left/Right also switches lists.
5. **Port pause/quit integration** — `Timer.cpp` frame-time clamp (`PORT_MAX_FRAME_MS` 100 ms, dropping the
   gap), `osw_linux.cpp` SIGTERM/SIGINT handler (quit, save settings, exit 0, 2 s SIGALRM fallback, SIGPIPE
   ignored), `hang_watchdog.cpp` SIGCONT resume handling.
6. **Launcher** (`port/Grand Theft Auto San Andreas.sh`, `pc/gtasa.sh`) — `GTASA_RENDERER=gles2`,
   `PS2ColourTone=1` for PS2 data, PocketOS pad remap, TERM trap, log straight to `log.txt` (no `tee` in the
   port's process group), exit 0 for normal/quit exits, no OSD/persistence code, no `amixer`, no
   `settings.conf` writes.
7. **Removed** the earlier port-side OSD and `persist-levels.sh`: PocketOS's updated port support draws the
   bars and persists volume/brightness itself (the `libasound` dependency is gone from the binary).
8. **Extracted PS2 disc folders** — both tools and both packages accept a `disc/` folder containing `.iso`/
   `.chd` or the disc's extracted files; the launcher converts automatically on first start (`ps2data/`) and
   plays.

---

## 📄 License

The port's own additions and the included modified sources are licensed under the **GNU General Public License
v3.0 or later** (`GPL-3.0-or-later`); the full licence text is in [`LICENSE`](LICENSE). Third-party libraries
keep their own licences, collected in [`port/gtasa/licenses/`](port/gtasa/licenses/) and
[`pc/licenses/`](pc/licenses/).

GTA: San Andreas is © Rockstar Games and Take-Two Interactive; this project is not affiliated with or endorsed
by them. It ships no game assets or data (no models, textures, audio, scripts or disc images) and requires the
user's own legally obtained PS2 disc dump.

## 🙏 Credits and licences

- [Almamu/sa_modern](https://github.com/Almamu/sa_modern) and contributors — the game's decompiled source and
  Linux port; [Polarrrris/reSA](https://github.com/Polarrrris/reSA) — librw rendering, PS2 import and PS2
  picture; [Polarrrris/reSA-PortMaster](https://github.com/Polarrrris/reSA-PortMaster) and
  [PortMaster-Ports](https://github.com/Polarrrris/PortMaster-Ports) — PortMaster packaging and disc tools.
- [aap/librw](https://github.com/aap/librw), SilentPatch (CookiePLMonster), libjpeg, zlib, libpng, libogg,
  libvorbis, OpenAL Soft, SDL2; licence texts are in `port/gtasa/licenses/` and `pc/licenses/`.
- GPL-3.0-or-later for the port's own additions (same as reSA). GTA: San Andreas belongs to Rockstar Games
  and Take-Two Interactive; this project is not affiliated with them.

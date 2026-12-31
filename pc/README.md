<p align="center">
  <img src="cover.png" alt="GTA: San Andreas — PS2 Edition cover" width="420">
</p>

# Grand Theft Auto: San Andreas — Linux x86_64 desktop build (OpenGL ES 2)

The same patched reSA source as the PortMaster handheld port, built natively for Linux x86_64 with the OpenGL
ES 2 renderer (RWMBR, SDL2, OpenAL). No game data or disc image is included: only use the dump of your own
legally purchased PS2 disc. We do not support piracy or provide game files or links to them.

## Requirements

- Linux x86_64, glibc 2.34 or newer
- SDL2 (`libSDL2-2.0.so.0`, 2.26 or newer)
- OpenGL ES 2.0 drivers through SDL2/EGL (Mesa's `llvmpipe`, Intel, AMD, NVIDIA, …; or Xvfb for headless use)
- About 5.5 GB free for the imported `ps2data/` folder
- A game controller (SDL2 mapping; physical A=Cross, B=Circle, X=Square, Y=Triangle) or the keyboard

OpenAL Soft 1.23.1 and libogg/libvorbis are bundled in `libs/`; the launcher puts them on `LD_LIBRARY_PATH`.

## Run

1. Unpack `gtasa-pc-x86_64.tar.gz` and enter the folder:
   `tar xzf gtasa-pc-x86_64.tar.gz && cd gtasa-pc-x86_64`
2. Put your own American PS2 disc dump into the **`disc/`** folder: either the disc image itself (`.iso` or
   `.chd`, SLUS-20946 v3.00, any name), or the extracted contents of the disc (`SYSTEM.CNF`, `SLUS_209.46` and
   the other files directly inside `disc/`). (Or copy the PC v1.0 folders `anim/ audio/ data/ models/ text/`
   and `stream.ini` into this main folder instead.)
3. Run `./gtasa.sh`.

No separate conversion step is needed: on first start the launcher finds the disc in `disc/` and converts it to
`ps2data/` automatically (about 5.4 GB, progress in the terminal and `log.txt`); afterwards the disc files can be
deleted and later starts go straight to the game. Saves, `sa.ini` and the shader cache go to `userfiles-ps2/` (or
`userfiles/` with the PC files) next to the game. `log.txt` holds the log of the last run.

### Updating from an older version

Download the new `gtasa-pc-x86_64.tar.gz` and either extract it next to the old folder and copy `ps2data/` and
`userfiles-ps2/` into the new `gtasa-pc-x86_64/`, or extract it over the old folder
(`tar xzf gtasa-pc-x86_64.tar.gz`): files not in the archive (`ps2data/`, `userfiles-ps2/`, disc files in `disc/`)
are left alone. Run `./gtasa.sh`; no re-import is needed while `ps2data/` is present, and saves, settings and
cheats favorites stay compatible.

Environment variables:

- `GTASA_PORT_WINDOWED=1 ./gtasa.sh` — window instead of full screen.
- `GTASA_RENDERER=gles2` — the only linked renderer (the default).
- `GTASA_PORT_TEST_PAD=/path/file` — test harness virtual pad/keyboard input (see the reSA sources).

In-game, hold **L1 + R1** and press **Select** (or press **F10**) for the cheats menu; keyboard arrows / PgUp /
PgDn / Enter / F / Tab / Left / Right / Esc work there too. The list is grouped by category with All/Favorites
tabs, ON/OFF toggle pills, favorite diamonds, a scrollbar and a result banner, drawn in a clean readable
Roboto Medium bitmap font.

## Build it yourself

```sh
# arm64 or x86_64 machine with Docker (Apple Silicon runs the x86_64 image through emulation):
docker build --platform linux/amd64 -t resa-pc-build -f build/Dockerfile.pc build
docker run --rm --platform linux/amd64 -v "$PWD:/work" -w /work resa-pc-build ./scripts/build-pc.sh
./scripts/package-pc.sh   # writes dist/gtasa-pc-x86_64/ and dist/gtasa-pc-x86_64.tar.gz
```

Same source and patches as the handheld port (`patches/resa-gles2.patch`): GL ES 2 renderer, PS2 colour tone,
PS2 paletted textures expanded to 32-bit by `ps2import`, mipmapped TXDs (base level when the console mip chain
is incomplete), cheats menu, frame-time clamp, SIGTERM/SIGINT saves and exits 0. No game code or assets are
included; see `licenses/` for the licences of the bundled libraries and GPL-3.0-or-later for reSA.

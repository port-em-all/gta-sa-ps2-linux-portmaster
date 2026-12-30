# Task: macOS and Windows x86_64 build scripts and launchers

In `/Users/tonysong/Projects/tonywei92/gta-sa-port`, add macOS and Windows x86_64 build scripts and launchers
for this port, using the same patched reSA source (`upstream-resa/`) and disc tools
(`upstream-portmaster-ports/disc`). Do not commit any game data, disc images, `ps2data`, user files or logs.

## Existing work to keep and follow

- Linux arm64 PortMaster: `port/`, `scripts/build.sh`, `scripts/package.sh`, `build/Dockerfile`
- Linux x86_64 desktop: `pc/`, `scripts/build-pc.sh`, `scripts/package-pc.sh`, `build/Dockerfile.pc`,
  `pc/gtasa.sh`, `pc/README.md`
- Patch: `patches/resa-gles2.patch`
- `README.md` and `LICENSE` (GPL-3.0-or-later); anti-piracy notice (own disc dump only)

## macOS

- Build natively on this Apple Silicon Mac (or Intel if universal is easy).
- Follow `upstream-resa/docs/macos-port.md` and `upstream-resa/port/macos`: macOS uses the **Metal** renderer
  (RWMBR on Metal), NOT the GL ES 2 renderer. Use Homebrew dependencies (SDL2, OpenAL Soft, libvorbis/ogg;
  movies/user tracks null as in the other builds) and bundle dylibs into the `.app` as upstream's
  `bundle.cmake` does.
- Keep the cheats menu, frame-time clamp, PS2 colour tone, PS2 texture/mipmap fixes and Save-on-quit behaviour.
- Add `scripts/build-mac.sh` that builds and packages (e.g. `dist/gtasa-mac-arm64.zip` or `.tar.gz` with
  `GTA San Andreas.app` plus a launcher/README). Add `mac/README.md` with requirements and how to supply the
  user's own PS2 disc dump.
- Actually run the mac build here and verify it starts (main menu / New Game if possible).

## Windows x86_64

- Follow `upstream-resa/package/build.conf`, `upstream-resa/package/build.sh windows` and
  `upstream-resa/port/mingw`. Build with clang mingw (in a Docker container if the host lacks the toolchain):
  `gta_sa.exe`, `SDL2.dll`, `OpenAL32.dll`/libopenal, libvorbis/ogg DLLs, plus `ps2disc.exe` and
  `ps2import.exe` via `upstream-portmaster-ports/disc/add.sh` with a `*mingw*` compiler (it adds `.exe` and
  skips `disc.sh`).
- Add `build/Dockerfile.win` + `scripts/build-win.sh` + `scripts/package-win.sh` and a Windows launcher
  (`gtasa.bat` or `gtasa.ps1`) that finds the `.iso`/`.chd`, runs `ps2import.exe` -> `ps2disc.exe put` ->
  `gta_sa.exe` with `--data`, sets `PS2ColourTone` via `sa.ini`, uses `userfiles-ps2` next to the exe, and
  shows errors.
- Package `dist/gtasa-win-x86_64.zip` with all DLLs, licenses, launcher and `win/README.md`.
- Verify PE architecture/imports with `file`/`objdump` and, if Wine is available, run to the main menu.

## Finish

- Update `README.md` with the macOS and Windows build/run sections.
- Keep the anti-piracy statement in every README (no game data included; use only your own legally obtained
  PS2 disc dump; piracy not supported).
- Add licenses for any bundled libraries.
- Don't commit build trees or game data.
- Commit and push to `https://github.com/port-em-all/gta-sa-ps2-linux-portmaster` (`main` branch).

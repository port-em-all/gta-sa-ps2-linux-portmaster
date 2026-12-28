# reSA-PortMaster

[reSA](https://github.com/Polarrrris/reSA) (GTA: San Andreas for PC, from
[sa_modern](https://github.com/Almamu/sa_modern) with its RenderWare replaced by librw) and its Vulkan renderer
[librw-vulkan](https://github.com/Polarrrris/librw-vulkan), packaged as a PortMaster port. Made for and played on the
R36S (Mali-G31, 1 GB of memory, dArkOS): 30 fps, with a small drop now and then.

![The game with the port's default settings](port/screenshot.jpg)

No game data is included. You need your own American PS2 disc, or the files of the PC game, version 1.0.

## Install

1. Download `gtasa.zip` from [Releases](../../releases) and unzip it into `roms/ports/`, or install it with PortMaster through the [PortMaster-Ports](https://github.com/Polarrrris/PortMaster-Ports) source.
2. Copy the image of your own American PS2 disc (SLUS-20946, version 3.00) into `roms/ports/gtasa/`: an `.iso` (4.5 GB) or a `.chd` (about 2.7 GB), with any file name. A FAT32 card can only take the `.chd`, its files can't be larger than 4 GB.
3. Start "Grand Theft Auto San Andreas" from Ports. The first start makes the game's files from the image, which takes some minutes and needs 5.6 GB more. Then the game starts, and you can delete the image.

If the card has no room for both, run `ps2import DISC.iso NEW_FOLDER` of [reSA](https://github.com/Polarrrris/reSA#build) on a Linux PC and copy the folder as `gtasa/ps2data`.

**With the PC version:** instead of step 2, copy the folders `anim`, `audio`, `data`, `models` and `text`, and the file `stream.ini`, of version 1.0 into `gtasa/` (4.7 GB). `movies` is not needed. Other PC versions are not tested; the mobile version and the Definitive Edition don't work.

Select + Start quits the game. It needs a Vulkan 1.3 driver, glibc 2.38 or newer, and SDL2, OpenAL and the Vulkan loader from the system. There is no
OpenGL ES version to fall back to.

There is another San Andreas port, made from the mobile version, that uses the same folder and launcher name. Don't
unzip this one over it.

The package:

- `gtasa/sa.ini.default` has the handheld's settings: 640x480, 30 fps, the lowest effects and draw distance, and 64 MB
  for streaming. The first launch copies it to `gtasa/userfiles/sa.ini`; delete that file to get the defaults back.
- `gtasa/userfiles/` holds the settings, the saves and the pipeline cache. The first launch builds the cache, so the
  first minutes stutter more.
- `gtasa/log.txt` is the log of the last run, and a crash leaves a report in `gtasa/userfiles/`.
- `gtasa/licenses/` holds the licenses of the libraries in the package.

`port/` has the port's files in the PortMaster repository layout. The game binary is only in the release zip.

## The PlayStation 2's picture and version

Options > Graphics > PS2 Graphics draws the scene as the PlayStation 2 did, also with the PC version's files.

With files made from the PlayStation 2 disc (`gtasa/ps2data`) this is on from the start, and settings and saves are in
`gtasa/userfiles-ps2/`: the two versions can't load each other's saves.

The game always runs its original 30 steps a second. A higher Frame Rate shows worked-out pictures between them.

## Build from source

The source is in [reSA](https://github.com/Polarrrris/reSA) and
[librw-vulkan](https://github.com/Polarrrris/librw-vulkan); this repository only holds the port's files. Each release
names the two commits it was built from. For aarch64, cross-compile with clang, lld and a Debian 13 sysroot (SDL2,
Vulkan, OpenAL, libogg, libvorbis, EGL and OpenGL ES):

```sh
git clone https://github.com/Polarrrris/reSA.git
git clone https://github.com/Polarrrris/librw-vulkan.git
git -C reSA submodule update --init thirdparty/gtasamf
cmake -S reSA/port/linux -B build-a64 -G Ninja -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_TOOLCHAIN_FILE="$PWD/reSA/port/linux/librw/aarch64-clang.cmake" -DCMAKE_SYSROOT=/path/to/sysroot \
  -DGTASA_PORT_ARCH=aarch64 -DGTASA_PORT_VULKAN=on -DGTASA_RWVK_DIR="$PWD/librw-vulkan"
cmake --build build-a64
```

`./pack.sh reSA librw-vulkan build-a64 /path/to/sysroot .` then makes `gtasa.zip`.

On an aarch64 Debian 13, `ci/build.sh` does all of it with the packages of `ci/packages.txt`. That is how GitHub builds
the releases. A release marked as a pre-release was built automatically and hasn't been played on a handheld yet.

## Known issues

- A rare crash while skipping the opening cutscene.
- The game has not been played from start to finish on this build. Keep backups of your saves.

## Credits

[Almamu and the sa_modern contributors](https://github.com/Almamu/sa_modern) for the game's source and its Linux port,
[aap and the librw contributors](https://github.com/aap/librw) for librw, and
[SilentPatch](https://github.com/CookiePLMonster/SilentPatch) for fixes. This software is based in part on the work of
the Independent JPEG Group.

reSA is under the [GNU General Public License, version 3](LICENSE) or any later version, and so are the files here.

Grand Theft Auto: San Andreas belongs to Rockstar Games and Take-Two Interactive. This project is not affiliated with or
endorsed by either.

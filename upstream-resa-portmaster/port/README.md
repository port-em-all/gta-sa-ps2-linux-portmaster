## Notes

Thanks to [Almamu and the sa_modern contributors](https://github.com/Almamu/sa_modern) for the game's source and its Linux port, aap for [librw](https://github.com/aap/librw), and [SilentPatch](https://github.com/CookiePLMonster/SilentPatch) for fixes.

The game is built from [reSA](https://github.com/Polarrrris/reSA), and its Vulkan renderer is [librw-vulkan](https://github.com/Polarrrris/librw-vulkan). It needs a Vulkan 1.3 driver and glibc 2.38 or newer; there is no OpenGL ES version.

## Installation

1. Copy the image of your own American PS2 disc (SLUS-20946, version 3.00) into `roms/ports/gtasa/`: an `.iso` (4.5 GB) or a `.chd` (about 2.7 GB), with any file name. A FAT32 card can only take the `.chd`, its files can't be larger than 4 GB.
2. Start "Grand Theft Auto San Andreas" from Ports. The first start makes the game's files from the image, which takes some minutes and needs 5.6 GB more. Then the game starts, and you can delete the image.

If the card has no room for both, run `ps2import DISC.iso NEW_FOLDER` of [reSA](https://github.com/Polarrrris/reSA#build) on a Linux PC and copy the folder as `gtasa/ps2data`.

**With the PC version:** instead of step 1, copy the folders `anim`, `audio`, `data`, `models` and `text`, and the file `stream.ini`, of version 1.0 into `gtasa/` (4.7 GB). `movies` is not needed. Other PC versions are not tested; the mobile version and the Definitive Edition don't work.

The first launch is slower while the graphics pipelines are built. They are kept in `ports/gtasa/userfiles/cache`.

Settings and saves are in `ports/gtasa/userfiles/`. Delete `sa.ini` there to get the default settings back. Select + Start quits the game.

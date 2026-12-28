# PortMaster-Ports

An **unofficial** [PortMaster](https://portmaster.games/) source: with it, PortMaster on your handheld lists, installs
and updates the ports below. It is not made, checked or supported by the PortMaster team. Please report problems with
these ports in their own repositories, not to PortMaster.

| Port | Your disc | Or | Needs |
|---|---|---|---|
| [GTA San Andreas](https://github.com/Polarrrris/reSA-PortMaster) (reSA) | PS2, SLUS-20946 | PC, version 1.0 | Vulkan 1.3, glibc 2.38 |
| [GTA Vice City](https://github.com/Polarrrris/reVC-PortMaster) (reVC) | PS2, SLUS-20552 | PC, classic version | Vulkan; OpenGL ES with the PC version |
| [GTA III](https://github.com/Polarrrris/re3-PortMaster) (re3) | PS2, SLUS-20062 | PC, classic version | Vulkan; OpenGL ES with the PC version |
| [GTA Liberty City Stories](https://github.com/Polarrrris/reLCS-PortMaster) (reLCS) | PS2, SLUS-21423 | | Vulkan, glibc 2.38 |
| [GTA Vice City Stories](https://github.com/Polarrrris/reVCS-PortMaster) (reVCS) | PS2, SLUS-21590 | | Vulkan, glibc 2.38 |
| [GTA Liberty City Stories, older version](https://github.com/Polarrrris/reLCS-Legacy-PortMaster) (reLCS Legacy) | PS2, converted on a PC | | Vulkan, or OpenGL ES |

**The five games are installed the same way:** install the port, copy the image (`.iso` or `.chd`) of your own American
PS2 disc into its folder in `ports`, start the game. The first start makes the game's files from it; then the image can be
deleted.

No game files are included. Each port's page says how much room it takes and what else works. The ports are for aarch64 and are
played on the R36S (dArkOS); other devices are untested.

## Install

1. Download `010_polarrrris.source.json` from the [latest release](../../releases/latest).
2. Copy it into the `config` folder inside PortMaster's folder. On dArkOS that is `/roms/tools/PortMaster/config/`.
3. Start PortMaster with Wi-Fi on. The ports are in the list with the others.

To remove the source, delete that file. The ports you installed stay.

**GTA III and Vice City** are also in PortMaster's own Multiverse source, under the same names. With this source
installed, PortMaster offers the versions here, marked "(Vulkan)", instead; your game files and saves stay where they
are. An update replaces `re3.ini` or `reVC.ini`, the settings files.

## How it works

`disc/` has what the ports share for that first start: `disc.sh`, which their launchers use, `ps2disc.cpp` and
`image.h`, which read the image (a `.chd` with [libchdr](https://github.com/rtissera/libchdr), in `libchdr/`), and `add.sh`,
which puts all of it into a port's package. III, Vice City and San Andreas also have the `ps2import`
of their own source, which converts the files.

`ports.json` lists the repositories. `tools/build.py` reads the latest release of each, checks the zip and writes the
list PortMaster downloads; a GitHub Action runs it every day and makes a release here when something changed. The ports
themselves are downloaded from their own repositories.

New versions are built automatically: the repositories of the ports call `.github/workflows/build-port.yml` here every day.
When the game or librw-vulkan has changed, that builds the port and puts it into the **test version** of its repository, a
pre-release named `nightly` (`tools/prerelease.py`). There is only one, always the newest build, and it takes no version
number. The list leaves it out.

Full releases (v1.9) are made by hand, when enough has come together and the test version was played on a handheld: Actions,
"publish", "Run workflow" in the repository of the port. That gives the same file a version number (`tools/publish.py`),
with everything new since the last full release in its notes. The next daily run offers it to everyone.

The games belong to Rockstar Games and Take-Two Interactive. This project is not affiliated with or endorsed by them.

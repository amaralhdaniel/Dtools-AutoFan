# AutoFan installer

Source code of the installer program in `AutoFan_<date>_<rev>_Installer.pkg`.

License: GNU GPL v3, see [LICENSE](../../LICENSE). The screen (`source/ins_screen.h`) is drawn by the installer itself and needs no webMAN MOD files.

The letters in `source/ins_font.h` were made from IBM Plex Mono, Copyright (c) 2017 IBM Corp., under the SIL Open Font License 1.1: see [OFL-IBM-Plex-Mono.txt](source/OFL-IBM-Plex-Mono.txt).

The AutoFan modules (`.sprx`) and the UserLand that this program copies are separate programs. They are freeware, their source code is not included here, and they are covered by [LICENSE_AUTOFAN.txt](../../LICENSE_AUTOFAN.txt).

To build it you need PSL1GHT and Tiny3D:

1. Copy the files to install into `pkgfiles/USRDIR/`. You can extract them from the released package.
2. Run `make pkg`.

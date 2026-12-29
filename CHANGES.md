# Changes against webMAN MOD 1.47.50h

This is a modified version of webMAN MOD. It is **not** an official webMAN MOD release.

This repository has only the files that were changed or added. Every other file is identical to
webMAN MOD 1.47.50h, by aldostools and contributors: https://github.com/aldostools/webMAN-MOD

To build the fork, copy these files over the webMAN MOD 1.47.50h source, keeping the folders.

## Modified files

| File | Lines added | Lines removed |
| --- | ---: | ---: |
| `include/cmd/setup.h` | 3 | 2 |
| `include/cpursx.h` | 289 | 73 |
| `include/feat/toggle_fps.h` | 1 | 1 |
| `include/ftp.h` | 16 | 6 |
| `include/init/wm_config.h` | 10 | 1 |
| `include/mount/mount.h` | 1 | 1 |
| `include/notify/led.h` | 2 | 0 |
| `include/poll/combos.h` | 69 | 28 |
| `include/poll/fancontrol.h` | 593 | 22 |
| `include/poll/fancontrol2.h` | 3 | 197 |
| `include/poll/poll.h` | 7 | 2 |
| `include/ps3mapi/stealth.h` | 1 | 1 |
| `include/scan/games_xml.h` | 1 | 1 |
| `include/setup.h` | 1127 | 110 |
| `include/www/www_client.h` | 7 | 0 |
| `include/www/www_page.h` | 4 | 4 |
| `include/www/www_start.h` | 11 | 5 |
| `main.c` | 11 | 0 |

## New files

| File | Lines |
| --- | ---: |
| `LICENSE_AUTOFAN.txt` | 54 |
| `_Projects_/autofan_installer/Makefile` | 80 |
| `_Projects_/autofan_installer/README.md` | 14 |
| `_Projects_/autofan_installer/pkgfiles/ICON0.PNG` | binary |
| `_Projects_/autofan_installer/source/OFL-IBM-Plex-Mono.txt` | 93 |
| `_Projects_/autofan_installer/source/ins_font.h` | 331 |
| `_Projects_/autofan_installer/source/ins_screen.h` | 70 |
| `_Projects_/autofan_installer/source/main.c` | 460 |
| `_Projects_/autofan_installer/tools/gen_ps2cfg_pack.py` | 50 |
| `_Projects_/wm_fork_installer/Makefile` | 76 |
| `_Projects_/wm_fork_installer/pkgfiles/ICON0.PNG` | binary |
| `_Projects_/wm_fork_installer/pkgfiles/ICON0_.PNG` | binary |
| `_Projects_/wm_fork_installer/source/main.c` | 298 |
| `_Projects_/wm_fork_installer/tools/stage_webman_files.py` | 33 |
| `include/SHA256SUMS.txt` | 30 |
| `include/poll/dfan_build.h` | 72 |
| `include/poll/dfan_clocks_gen.h` | 33 |
| `include/poll/dfan_diag.h` | 936 |
| `include/poll/dfan_ebase.h` | 229 |
| `include/poll/dfan_emerg_gen.h` | 10 |
| `include/poll/dfan_engines_gen.h` | 19 |
| `include/poll/dfan_engines_meta.h` | 28 |
| `include/poll/dfan_kbase.h` | 375 |
| `include/poll/dfan_kiss.h` | 415 |
| `include/poll/dfan_p8_base.h` | 304 |
| `include/poll/dfan_presets_gen.h` | 82 |
| `include/poll/dfan_vshfps_gen.h` | 41 |
| `include/poll/engines/AUTOFAN_CLOCKS.txt` | 27 |
| `include/poll/engines/AUTOFAN_DIAG.txt` | 30 |
| `include/poll/engines/AUTOFAN_PRESETS.txt` | 25 |
| `include/poll/engines/README_ENGINE_API.txt` | 99 |
| `include/poll/engines/VshFpsCounter.yaml` | 31 |
| `include/poll/engines/dfan_p8_base.h` | 304 |
| `include/poll/engines/flc.h` | 277 |
| `include/poll/engines/pid.h` | 447 |
| `include/poll/engines/pli.h` | 259 |
| `include/poll/engines/tsm.h` | 269 |
| `include/poll/fanlite.h` | 3405 |
| `include/poll/syscon_dut.h` | 601 |
| `tools/scan_engines.py` | 1225 |

## Unchanged webMAN MOD files used by the fork installer

They are not included here. Copy them from the webMAN MOD source before building.

| Needed at | Copy from webMAN MOD |
| --- | --- |
| `_Projects_/wm_fork_installer/pkgfiles/USRDIR/icons/icon_wm_ps2.png` | `_Projects_/updater/pkgfiles/USRDIR/icons/icon_wm_ps2.png` |
| `_Projects_/wm_fork_installer/pkgfiles/USRDIR/icons/icon_wm_ps3.png` | `_Projects_/updater/pkgfiles/USRDIR/icons/icon_wm_bdv.png` |
| `_Projects_/wm_fork_installer/pkgfiles/USRDIR/icons/icon_wm_psp.png` | `_Projects_/updater/pkgfiles/USRDIR/icons/icon_wm_psp.png` |
| `_Projects_/wm_fork_installer/pkgfiles/USRDIR/icons/icon_wm_psx.png` | `_Projects_/updater/pkgfiles/USRDIR/icons/icon_wm_psx.png` |
| `_Projects_/wm_fork_installer/source/font.c` | `_Projects_/updater/source/font.c` |
| `_Projects_/wm_fork_installer/source/font.h` | `_Projects_/updater/source/font.h` |
| `_Projects_/wm_fork_installer/source/gui.h` | `_Projects_/updater/source/gui.h` |

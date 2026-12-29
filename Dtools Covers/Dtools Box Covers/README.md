# Dtools Box Covers

Box covers for **PS1 and PS2** games, without the console banner. There is **one cover per game**, and it serves every region, disc and edition of that game.

| Console | Games | Title IDs |
| --- | :-: | :-: |
| PS1 | 876 | 3,283 |
| PS2 | 399 | 1,705 |

Download `Dtools Box Covers.pkg` (28.2 MB) from [Releases](https://github.com/amaralhdaniel/Dtools-AutoFan/releases/latest). The games and title IDs are in [LIST.md](LIST.md).

## Install

1. Install AutoFan 2026-12-27 r13 or newer. Older versions do not read this package.
2. Copy the `.pkg` to a USB drive and install it on the XMB.
3. Open the AutoFan VSH Menu (L2+R2) and run **GAME LIST REFRESH**, for the Games folder on the XMB.
4. If the UserLand is open, close it and open it again.

To remove it, delete the folder `/dev_hdd0/game/DTBC00001`. Your games are not touched.

## When a box cover is used

| Place | Result |
| --- | --- |
| Games folder on the XMB | Used when the game has no ICON0 |
| UserLand, Cover Art on `ICON0 (Default)` | Used when the game has no ICON0 |
| UserLand, Cover Art on `Box Covers` | Used first |

When a game is not in this package, AutoFan looks for its cover in the webMAN cover pack, if installed. webMAN MOD and multiMAN keep using their own pack: they do not read this one, and this one does not change theirs.

## How it works

```
/dev_hdd0/game/DTBC00001/USRDIR/
    PS1/SLUS00594.JPG      one cover per game
    PS1-1.IDX              title ID -> cover
    PS2/SLUS20811.JPG
    PS2-1.IDX
```

The `.IDX` files are plain text, sorted, with 20 bytes per line: `SLES51967 SLUS20811`. AutoFan finds the cover with a binary search, without reading the folder.

## Preview

**PS1**

![PS1 covers](preview_PS1.jpg)

**PS2**

![PS2 covers](preview_PS2.jpg)

## Credits

High resolution covers from [xlenore/psx-covers](https://github.com/xlenore/psx-covers) and [xlenore/ps2-covers](https://github.com/xlenore/ps2-covers). Game titles from [libretro-database](https://github.com/libretro/libretro-database) (CC BY-SA 4.0) for PS1 and [PCSX2 GameIndex](https://github.com/PCSX2/pcsx2) (GPL-3.0) for PS2. Popularity, and the regions of the same game, from [Wikidata](https://www.wikidata.org) (CC0).

### Special thanks

Special thanks to **xlenore** and everyone who contributed to [psx-covers](https://github.com/xlenore/psx-covers) and [ps2-covers](https://github.com/xlenore/ps2-covers). All the covers in this package come from their work. If you like them, please star their repositories.

AutoFan is an independent project and is not affiliated with them. Please report problems with this package, or missing covers, here and not in their repositories. If you are the author and want something changed or removed, open an issue here.

Cover art belongs to its publishers and is used only to identify the games. No game is included.

# Dtools Virtual Classics

Icons, backgrounds and music for **PS2, PS1 and PSP** games on the PS3, and clean icons for **PS3** games, using the same file names as PS3 games: `ICON0`, `PIC0`, `PIC1` and `SND0`.

PS3 games already carry these files. PS2 and PS1 games do not, so AutoFan reads them from this data package. For PS3 games there is an optional package that only changes the icon: every game gets its logo in the same format, without a background.

- [Packages](#packages)
- [Requirements](#requirements)
- [Install](#install)
- [Where each file is used](#where-each-file-is-used)
- [Game compatibility](#game-compatibility)
- [Folders and game IDs](#folders-and-game-ids)
- [File formats](#file-formats)
- [Add your own game](#add-your-own-game)
- [Problems](#problems)
- [Credits and rights](#credits-and-rights)

## Packages

There is one package per type and per console. Install only the ones you want: they share the same folder and complete each other.

| Package | Contents |
| --- | --- |
| `Dtools Virtual Classics PIC10-PS1.pkg` | Images for PS1 games (ICON0) |
| `Dtools Virtual Classics PIC10-PS2.pkg` | Images for PS2 games (ICON0, PIC1 and, when available, PIC0) |
| `Dtools Virtual Classics PIC10-PSP.pkg` | Images for PSP games (ICON0 and PIC1) |
| `Dtools Virtual Classics PIC10-PS3.pkg` | Icons for PS3 games (ICON0), one per game for all its regions |
| `Dtools Virtual Classics SND0-PS2.pkg` | Music for PS2 games |

Download them from [Releases](https://github.com/amaralhdaniel/Dtools-AutoFan/releases/latest). GitHub shows dots in place of the spaces in the file names. The complete list of files is in [LIST.md](LIST.md), and the PS3 games are in [LIST_PS3.md](LIST_PS3.md).

Box covers are in a separate package: [Dtools Box Covers](../Dtools%20Box%20Covers).

PS1, PS2 and PSP games included today:

| ID | Console | Game | Region | ICON0 | PIC1 | PIC0 | SND0 |
| --- | --- | --- | --- | :-: | :-: | :-: | :-: |
| SCUS94423 | PS1 | Ape Escape | USA | yes | - | - | - |
| SCUS94900 | PS1 | Crash Bandicoot | USA | yes | - | - | - |
| SCES01420 | PS1 | Crash Bandicoot 3: Warped | Europe | yes | - | - | - |
| SCUS94426 | PS1 | CTR: Crash Team Racing | USA | yes | - | - | - |
| SLUS00077 | PS1 | Doom | USA | yes | - | - | - |
| SCUS94194 | PS1 | Gran Turismo | USA | yes | - | - | - |
| SCUS94455 | PS1 | Gran Turismo 2 | USA | yes | - | - | - |
| SCUS94488 | PS1 | Gran Turismo 2 | USA | yes | - | - | - |
| SLUS00106 | PS1 | Grand Theft Auto | USA | yes | - | - | - |
| SLUS00789 | PS1 | Grand Theft Auto 2 | USA | yes | - | - | - |
| SLUS01059 | PS1 | Marvel vs. Capcom: Clash of Super Heroes | USA | yes | - | - | - |
| SLUS00594 | PS1 | Metal Gear Solid (Disc 1) | USA | yes | - | - | - |
| SLUS01212 | PS1 | Metal Slug X | USA | yes | - | - | - |
| SLUS00605 | PS1 | Mortal Kombat 4 | USA | yes | - | - | - |
| SLUS00330 | PS1 | Mortal Kombat Trilogy | USA | yes | - | - | - |
| SLUS00620 | PS1 | Need for Speed III: Hot Pursuit | USA | yes | - | - | - |
| SLUS00439 | PS1 | Pac-Man World: 20th Anniversary | USA | yes | - | - | - |
| SLUS00005 | PS1 | Rayman | USA | yes | - | - | - |
| SLUS00748 | PS1 | Resident Evil 2: Dual Shock Ver. (Disc 1) | USA | yes | - | - | - |
| SLUS00423 | PS1 | Street Fighter Collection (Disc 1) | USA | yes | - | - | - |
| SLUS00402 | PS1 | Tekken 3 | USA | yes | - | - | - |
| SLUS01066 | PS1 | Tony Hawk's Pro Skater 2 | USA | yes | - | - | - |
| SLUS00868 | PS1 | Vigilante 8: 2nd Offense | USA | yes | - | - | - |
| SLUS20685 | PS2 | Ape Escape 2 | USA | yes | - | - | - |
| SLUS21376 | PS2 | Black | USA | yes | - | - | - |
| SLUS21596 | PS2 | Burnout Dominator | USA | yes | - | - | - |
| SLUS20649 | PS2 | Crash Nitro Kart | USA | yes | - | - | - |
| SCUS97177 | PS2 | Downhill Domination | USA | yes | - | - | - |
| SCUS97102 | PS2 | Gran Turismo 3: A-Spec | USA | yes | - | - | - |
| SCUS97328 | PS2 | Gran Turismo 4 | USA | yes | yes | - | yes |
| SLUS20946 | PS2 | Grand Theft Auto: San Andreas | USA | yes | - | - | - |
| SLUS20552 | PS2 | Grand Theft Auto: Vice City | USA | yes | - | - | - |
| SLUS20486 | PS2 | Marvel vs. Capcom 2 | USA | yes | - | - | - |
| SLUS21370 | PS2 | Mega Man X Collection | USA | yes | - | - | - |
| SLUS21543 | PS2 | Mortal Kombat: Armageddon | USA | yes | - | - | - |
| SLUS21087 | PS2 | Mortal Kombat: Shaolin Monks | USA | yes | - | - | - |
| SLUS21351 | PS2 | Need for Speed: Most Wanted (Black Edition) | USA | yes | yes | - | - |
| SLUS20811 | PS2 | Need for Speed: Underground | USA | yes | yes | - | - |
| SLUS21065 | PS2 | Need for Speed: Underground 2 | USA | yes | yes | - | - |
| SCUS97472 | PS2 | Shadow of the Colossus | USA | yes | yes | - | yes |
| ULUS10015 | PSP | Spider-Man 2 | USA | yes | yes | - | - |
| ULUS10317 | PSP | Spider-Man 3 | USA | yes | yes | - | - |
| ULUS10389 | PSP | Spider-Man: Web of Shadows | USA | yes | yes | - | - |

Another region has another ID, so it needs its own folder. PS3 icons are different: one icon serves all the regions.

### Preview

**PS1, ICON0**

![ICON0 of the PS1 games](preview_PS1_ICON0.jpg)

**PS2, ICON0 and PIC1**

![ICON0 of the PS2 games](preview_PS2_ICON0.jpg)
![PIC1 of the PS2 games](preview_PS2_PIC1.jpg)

**PSP, ICON0 and PIC1**

![ICON0 of the PSP games](preview_PSP_ICON0.jpg)
![PIC1 of the PSP games](preview_PSP_PIC1.jpg)

**PS3, ICON0**

![ICON0 of the PS3 games](preview_PS3_ICON0.jpg)

## Requirements

- PS3 with CFW and Cobra, or HEN.
- AutoFan modular, version 2026-12-27 or newer (`AutoFan_<date>_<rev>_Installer.pkg`). The PS3 icons need 2026-12-27 r15 or newer.
- About 45 MB free on the internal hard disk for the current packages.

These packages only add images and music. They do not make a game run on a console that cannot run it.

## Install

1. Copy the `.pkg` files to a USB drive and install them on the XMB, in any order.
2. Open the AutoFan VSH Menu (L2+R2) and run **GAME LIST REFRESH**. The Games folder keeps the old icons until you do this.
3. Restart the XMB.

To remove everything, delete the **Dtools Virtual Classics** data on the XMB, or the folder `/dev_hdd0/game/DTVC00001`. This removes the files of all the packages. Your games are not touched.

## Where each file is used

| File | UserLand | Games folder on the XMB | webMAN MOD and the AutoFan webMAN fork |
| --- | --- | --- | --- |
| `ICON0.PNG` | Game icon | Game icon | Not used |
| `PIC1.PNG` | Background | Not used | Not used |
| `PIC0.PNG` | Logo or text over the background | Not used | Not used |
| `SND0.AT3` | Music, repeats | Not used | Not used |

In the UserLand, the background and the music start only when the game is **mounted** or its **disc is in the drive**. Moving the cursor over a game is not enough. The music stops when you select another game, unmount or start the game.

### UserLand settings

In **Settings**, the Appearance page has these options:

| Option | Default | Effect |
| --- | --- | --- |
| Cover Art PS2/PS1/PSP | ICON0 (Default) | `Box Covers` looks for a box cover first. `Media Icons` ignores ICON0 and covers |
| Game Wallpapers (PIC1/PIC0) | On | Turns the backgrounds on or off |
| Game Music (SND0) | On | Turns the music on or off |

### What is shown when a file is missing

| Missing file | Result |
| --- | --- |
| ICON0 | PS3: the original icon of the game. PSP: the icon inside the ISO. Then, for all consoles: the box cover from Dtools Box Covers or webMAN, if installed. Then the media icon |
| PIC1 | PSP: the background inside the ISO, if it has one. PS2 and PS1: the UserLand theme |
| PIC0 | PSP: the PIC0 inside the ISO, only when PIC1 also comes from the ISO. PS2 and PS1: nothing is drawn over the background |
| SND0 | PSP: the music inside the ISO, if it has one. PS2 and PS1: silence |

A PSP game usually needs only ICON0 and PIC1. The original music inside the ISO keeps playing, and the small PIC0 inside the ISO is not drawn over your PIC1 (AutoFan 2026-12-27 r11 or newer).

## Game compatibility

AutoFan finds the images by the **game ID**, which it reads from inside the disc or image. The file name does not matter.

| Media | ID is read | ICON0 | PIC1, PIC0, SND0 | Notes |
| --- | :-: | :-: | :-: | --- |
| PS2 `.iso` | yes | yes | yes | Mounting needs CFW. On HEN the game is listed, but cannot be mounted |
| PS2 `.iso.0` (split) | yes | yes | yes | Same as `.iso` |
| PS2 `.bin` (CD games) | yes | yes | yes | Same as `.iso` |
| PS2 `.bin.enc` | no | no | no | The image is encrypted, so the ID cannot be read |
| PS2 disc | yes | yes | yes | UserLand only |
| PS1 `.bin`, `.img`, `.iso` | yes | yes | yes | |
| PS1 disc | yes | yes | yes | UserLand only |
| PSP `.iso` | yes | yes | yes | This package has priority over the files inside the ISO |
| PSP `.cso` | no | no | no | The image is compressed, so the ID cannot be read. Convert it to `.iso` |
| PS3 games | yes | yes | - | Only ICON0. Background and music are the ones from the game itself. The files of the game are not changed |

The disc rows are "UserLand only" because the Games folder lists files on the hard disk and USB drives, not discs.

## Folders and game IDs

Everything is stored in one place on the console:

```
/dev_hdd0/game/DTVC00001/
    ICON0.PNG                  icon of the package itself
    PARAM.SFO
    USRDIR/
        PS2/
            SCUS97328/         one folder per game ID
                ICON0.PNG
                PIC0.PNG
                PIC1.PNG
                SND0.AT3
                SND0.TXT       music credits, not read by AutoFan
        PS1/
        PSP/
        PS3/
            BLUS30418/         one folder per game, for all its regions
                ICON0.PNG
        PS3-1.IDX              title ID -> folder
```

`PS3-1.IDX` is plain text, sorted, with 20 bytes per line: `BLES00680 BLUS30418`.

The folder name is the ID with only capital letters and numbers:

| ID on the disc | Folder |
| --- | --- |
| `SCUS_973.28` | `PS2/SCUS97328` |
| `SLUS-21065` | `PS2/SLUS21065` |
| `ULUS-10267` | `PSP/ULUS10267` |

File names must be in capital letters, exactly as shown.

## File formats

| File | Recommended | Largest size accepted | Transparency |
| --- | --- | --- | --- |
| `ICON0.PNG` | 320x176, 32-bit PNG | 384x384 | yes |
| `PIC0.PNG` | 1000x560, 32-bit PNG | 1024x600 | yes |
| `PIC1.PNG` | 1920x1080, 24-bit PNG | 1920x1080 | no |
| `SND0.AT3` | ATRAC3, 48 kHz, stereo, 144 kbps, 30 to 45 s | 6 MB | - |

The UserLand ignores a file larger than these limits, as if it was not there. Save the PNG files without interlacing.

### Where the art comes from

1. Start from the **original box cover in high resolution**, from the same region as the game ID. The front should be at least 2000 pixels high.
2. The logo on the cover becomes ICON0. The main subject (car, character, creature) and the scenery become PIC1.
3. The cover is vertical and PIC1 is horizontal. Extend the scenery to the sides, using the front and the back of the box, and keep the colors and the light of the cover.
4. Keep the main subject faithful to the cover. Only the scenery should be extended.
5. Remove everything that belongs to the box: the "PlayStation 2" strip, age rating, barcode, publisher logos, texts and the game logo.

### ICON0

The same icon is shown on three backgrounds: the dark XMB, the almost black cards of the UserLand and, when the game is mounted, directly over PIC1 with a **white glow** around the logo. Black letters disappear on the first two. Pure white letters disappear in the white glow, even over a dark PIC1.

| Letters | On black | Mounted, light PIC1 | Mounted, dark PIC1 |
| --- | :-: | :-: | :-: |
| Black | not readable | readable | readable |
| Pure white | readable | not readable | not readable |
| **Light with a dark outline** | **readable** | **readable** | **readable** |

- Use the game logo on a transparent background, not the whole cover.
- Change black or dark gray letters to a light color, near `#F5F5F5`. Keep the colored parts of the logo.
- Add a dark outline of 2 pixels, near `#101218`, around the logo. A logo that already has a dark frame does not need it.
- Do not add a white glow to the file. The UserLand draws it.
- Leave 8 pixels free at the sides and 6 at the top and bottom, including the outline.
- Make the main name at least 24 pixels high. In the row of games the icon is about one third of its size.

### PIC1

The UserLand draws the menu over the picture, so **the center of the useful area is not the center of the screen**. It is lower and more to the right:

![Free area of PIC1](pic1_layout.svg)

| Area at 1920x1080 | Position | Covered by |
| --- | --- | --- |
| Top | y from 0 to 285 | Clock, avatar and row of games |
| Bottom left | x from 0 to 500, y from 500 to 960 | Large icon, title and Play button |
| **Free** | **x from 520 to 1880, y from 285 to 1040** | **Nothing, except PIC0** |
| **Useful center** | **x 1200, y 665** | |

- Center the main subject near x 1200, y 665.
- Never place a face, or the front of a car, above y 285: it would be behind the row of games. Sky and buildings can be there.
- Keep the left side calm: road, fog, sky or shadow. No faces, texts or logos.
- The game title and the clock are always white, so these two places must be dark enough:

| Place | Area | Minimum contrast with white | Lightest gray allowed |
| --- | --- | :-: | :-: |
| Game title | x 120 to 560, y 770 to 820 | 4.5:1 | `#767676` |
| Clock | x 1700 to 1840, y 44 to 92 | 3:1 | `#949494` |

- If the picture is light, darken only these corners with a soft gradient, using a dark color from the picture. Start at 35% and stop when the text is readable. Above 65%, change the picture instead.
- If you mirror the picture, keep texts, plates, numbers and brands the right way around.

### PIC0

- It is optional. It is drawn in a 1000x560 box, starting at x 768, y 392, on top of the PIC1 subject. If you use it, keep PIC1 calm in that area. A smaller picture keeps its proportion and is centered in the box.
- Keep the background transparent. If PIC0 has no transparency and PIC1 is a normal picture, the UserLand shows PIC0 as the large game image on the left, in place of ICON0.
- Do not repeat the ICON0 logo.

### SND0

| Item | Rule |
| --- | --- |
| Length | 30 to 45 seconds, about 38 is ideal |
| Start | At a strong point of the song, not in silence or a long introduction |
| End | At the end of a bar, because the music repeats from the start |
| Fade in | 0.1 s if it starts with a beat, 0.3 s if it starts softly |
| Fade out | 1.5 s if it ends on the bar, 2 to 2.5 s if it cuts a phrase |
| Volume | -21 LUFS, peaks up to -9 dB, so that all games sound the same |
| Format | ATRAC3, 48 kHz, stereo, 144 kbps, about 700 KB |

- Exact length: `bars x beats per bar x 60 / BPM`. For example, 16 bars of 4 beats at 100 BPM are 38.4 seconds.
- Listen to the end followed by the start before converting. There should be no click, silence or broken rhythm.
- The file must be ATRAC3 or ATRAC3plus with a RIFF header. Renaming an MP3 or WAV does not work.
- 44.1 kHz and 32 kHz also work and are converted while playing.

To prepare the audio with [ffmpeg](https://ffmpeg.org), taking 38 seconds from the start of the song:

```
ffmpeg -ss 0 -t 38 -i song.mp3 -af "loudnorm=I=-21:TP=-9,afade=t=in:d=0.1,afade=t=out:st=36.5:d=1.5" -ar 48000 -ac 2 song.wav
```

Then convert `song.wav` to ATRAC3 with an encoder that writes a complete header, including the `fact` block.

## Add your own game

You do not need to build a package. Copy the files with FTP:

1. Find the game ID. It is on the disc and on the spine of the box, for example `SLUS-21065`.
2. Create the folder `/dev_hdd0/game/DTVC00001/USRDIR/PS2/SLUS21065/`. Use `PS1` or `PSP` for the other consoles.
3. Copy the files into it. All of them are optional: only `ICON0.PNG` already gives the game an icon.
4. Run **GAME LIST REFRESH** in the VSH Menu and restart the XMB.

For a PS3 game, use the folder `PS3` and the ID without the hyphen, and add one line to a file `PS3-2.IDX`, for example `BLUS30001 BLUS30001`. Each line has exactly 20 bytes (Unix line ending) and the lines must be in alphabetical order.

Keep a copy of your files. Installing a newer package replaces the files of the games it contains.

## Problems

| What you see | What to do |
| --- | --- |
| The UserLand shows the new icon, but the Games folder shows the old one | Run **GAME LIST REFRESH** and restart the XMB |
| No icon in either place | Check that the folder matches the game ID and region, and that the names are in capital letters |
| The icon is there, but no background or music | Mount the game. Then check that Game Wallpapers and Game Music are on |
| One image does not appear | It is probably larger than the limit in [File formats](#file-formats) |
| No music | Check that the file is really ATRAC3, 6 MB or smaller |
| `PS2 ISO: CFW ONLY` | HEN cannot mount PS2 `.iso` files |

## Credits and rights

| File | Credit |
| --- | --- |
| `SCUS97328/SND0.AT3` (Gran Turismo 4) | "Cop A Feel", [music by audionautix.com](https://audionautix.com) (Jason Shaw), [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/). Shortened to 38 seconds, volume adjusted and converted to ATRAC3 |
| `SCUS97472/SND0.AT3` (Shadow of the Colossus) | ["The Ancient Legend"](https://opengameart.org/content/the-ancient-legend) by Vitalezzz, [CC0 1.0](https://creativecommons.org/publicdomain/zero/1.0/). Shortened to 44 seconds, volume adjusted and converted to ATRAC3 |

This music is not from the game soundtracks.

Some PS2 logos come from the [LaunchBox Games Database](https://gamesdb.launchbox-app.com).

The PS3 logos come from [Wikimedia Commons](https://commons.wikimedia.org), the [LaunchBox Games Database](https://gamesdb.launchbox-app.com), [GameTDB](https://www.gametdb.com) and from the icons and covers of the games. The source and the license of each one are in [LIST_PS3.md](LIST_PS3.md).

Game names, logos and artwork belong to their owners and are used only to identify the games. This project is not affiliated with Sony or with the game publishers. No game is included.

If you share your own package, use only music that you have the right to publish.

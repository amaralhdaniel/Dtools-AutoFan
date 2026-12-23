PlayStation 3 Fan Control and Per-game Overclock or Underclock Modular

pkg folder: last build update: 2026-12-23 

Dtools Webman Fork pkg_1.47.50h folder: last build update: 2026-12-23

Dtools Webman Fork pkg_1.47.50h folder: backup build update: 2026-12-15


-----------------------------------------------------------------------

Current "Legacy" Code Control (2026-12-22)

0.0% - Fan Control Engines

13.1% - Clocks/YAML

3.0% - Host Contracts (IPC/PRX/IDX)

100.0% - PS3HEN Layer


ON-DEMAND VIA VSH MENU


4.1% - FTP  (High-performance FTP server, with virtual _tar compatibility)

20.0% - Game Mount / Scanner  

45.0% - Cobra Mount / PS2CFG (header)

35.0% - Proxy XMB 

30.0% - Artemis

4.2% - PS2 .CONFIG


80.1% - PKG Installer (PSL1GHT)


NOT IMPLEMENTED

0% - HTTP Web Server

0% - VshFpsCounter


-----------------------------------------------------------------------

Hello! This project focuses on preserving PS3 hardware specifically models with backward compatibility, though it works on all versions.

-----------------------------------------------------------------------
The project follows the KISS philosophy...  Keep it Simple,  


》》》 RAM usage is ~160 KB. (VSH FREE ~2500kb)

》》》 The full installer is ~360 KB.

 you only need to keep enabled the features you actually intend to use.

》》》 It’s highly efficient, uses minimal RAM, enables ultra-fast game loading, and features

》》》 Fan controller with 1Hz precision and four high-performance algorithms. (The Fan Control is a ♫♫ SMOOTH OPERATOR ♫♫ 😂)


**** AutoFan doesn’t make the console’s LED blink during boot or at any other time flashing yellow lights tend to make PS3 users nervous! 😂 webMAN has a habit of scaring people.

-----------------------------------------------------------------------

Here’s the reality: the factory Syscon on the CECHA model runs very hot.. it can reach 76°C before the fan speed increases.


My target temperature is also around 70°C. You can set it to whatever you like 58°C? Sure! You’ll get the best lowest possible fan speed for your target temperature.

For the CECHA model, the "sweet spot" balancing low temperatures against fan speed and noise


》》》 55 - 58°C ( With a "delid" performed, temperatures become achievable at a fan speed of about 35–37% (you can test this yourself at home by setting a fixed fan speed using your Evilnat + Cobra CFW);

》》》 58 - 64°C is the second range,

》》》 64 – 68°C the third,

》》》 68 – 72°C the fourth;


》》》 Beyond that, it’s just extra heat with no significant gain in rotational speed (this applies to a room at 24–26 °C). The poor heatsink can only blow ambient air—if that air is already hot, we’ve got a problem.


A tip before installing any fan control plugin: have you ensured good pressure between the heatsink and the Cell BE and RSX processors? Did you use some kind of shim or spacer behind the board before tightening the clamps? This is important, regardless of whether or not you've performed a "delid." With my fan control setup, the fan starts at 20% speed during a cold boot then adjusts based on the temperature of the third sensor (the SB/Southbridge sensor).

Generally, with an ambient temperature between 24°C and 26°C, I see fan speeds of 24% 26% during light workloads, and 28% 31% sometimes reaching 32% or 33% during demanding gameplay. These figures come from my own tests on a CHECHA00 model.

We are looking for volunteers to test the project, provide honest feedback, and suggest new features.


The downside of using fixed steps is that you can't keep the fan speed as low as possible for your target temperature; you might have noticed the temperature being lower than your target, but with a higher fan speed than you wanted—or perhaps it ended up being warmer? I doubt it... Anyway, I agree that there are many advantages to not messing with any plugins. Still, I was curious about having the fan speed exactly "where I want it," and today I’ve managed to achieve that through four different methods—though one or two were discarded because they weren't practical (they required hardware "calibration").


》》》  modify the Syscon EEPROM via UART with a new DUT table (TempU, TempD, etc.)... well, most people don’t have access to that.

Please feel free to ask questions or suggest new features!


-----------------------------------------------------------------------
CONTROLLES SHORTCUTS: (DUALSHOCK 3)

L2+R2: VSH MENU (disable L2)

L1+R1: popup1 temprature (disable L1)

L3+R3: popup1 hardware/temprature/clocks/vsh ram free (disable L3)

-----------------------------------------------------------------------
Brook Wingman XE 2


I recommend using the Brook Wingman XE 2 with a nice DualSense controller of your choice; it even works in PS2 mode! (Wingman, sponsor us! 😂)


-----------------------------------------------------------------------

I’ve tested several different methods, including the one you mentioned:

1- Fixed steps (a solid, straightforward approach that works well).

2- Linear PWM ramp.

The current algorithms are:

3- FLC – Fuzzy Logic Control: Simply put, an algorithm widely used in data center cooling systems.

4- PID – Proportional-Integral-Derivative: Used in Linux servers.

5- PLI – Piecewise Linear Interpolation: Utilizes your console's original Syscon duty tables, interpolated based on the temperature "target" value selected in the interface.

6- TSM – Thermal State Machine: Systematic and methodical; it performs the fewest fan speed adjustments and reversals. It features a more complex logic—which required the most development time—and includes code that has persisted across several versions.

-----------------------------------------------------------------------


AutoFan plugin utilizes all 9 of the Syscon’s DUT tables (plus the dummy table), but it doesn’t rely on simple, fixed 10-step curves.

While those are certainly practical and well-defined, my approach employs four different closed-loop algorithms, 

featuring double-precision readings and a 1 Hz refresh rate. This brings state-of-the-art fan control technology to the PS3. 

Given the inherent limitation, the inability to read the actual power consumption (in watts) of the chips—this is the best possible solution; 

in fact, I would argue that it yields better results than the fan control systems found in the PS4 or PS5. (Fan control for PS4 or PS5? Who knows!)

If you’d like to learn more or discuss this further, feel free to reach out!

-----------------------------------------------------------------------

See below for some of the main functions you can access with it

May I have your permission to talk about my project focused on the preservation of the PlayStation 3’s backward-compatible hardware, as well as features for quality-of-life improvements and game preservation? You can change the DVD and Blu-ray region settings on your CECHA00 model and play any game; see some of the key features below.


AutoFan includes features like per-game clock settings (overclocking and underclocking), four different fan control options, a high-performance FTP server, Artemis functions, and PS2 auto-config (You can use it to manage files for unlocking frame rates in PS2 games), view detailed hardware configuration for your console, and much more. While these things could likely be done through other methods, this plugin brings everything together in one place.

PS3 plugin for changing the region of games and movies on the console (BD region and DVD region)

Leave the disc drive empty, install this plugin, and change the BD REGION and DVD REGION settings; the console will restart, then insert the disc into the drive and you're all set.

Evilnat is just the raw "OS"; the Cobra payload automatically manages settings based on NTSC or PAL configurations, specifically regarding 60Hz vs. 50Hz, which alters the video mode for the PS1 BIOS. However, Cobra does not handle region settings for Blu-ray movies, DVDs, or PS2 games

-----------------------------------------------------------------------




<img width="1920" height="2090" alt="AUTOFAN_MODULAR_QUICK_GUIDE_LIGHT" src="https://github.com/user-attachments/assets/62e34c81-efac-4c30-9aee-60aa1588211a" />



PlayStation 3 Fan Control and Per-game Overclock or Underclock (webman 1.47.50h Fork ) (last build update: 2026-12-15)

<img width="762" height="469" alt="Auto_Fan_Scr1" src="https://github.com/user-attachments/assets/2d48a553-1f4b-4035-8af4-7efc6db6a520" />

The PS2 mode clock speed is calculated automatically based on the target temperature set in the interface; you can edit it if you wish.
         
<img width="1722" height="1055" alt="Auto_Fan_Scr2" src="https://github.com/user-attachments/assets/731540dc-06a5-44f5-827e-9aded445d5d8" />


The reading and practical application of the SB (Southbridge) sensor is a key differentiator.
The three sensors are read as floating-point values; however, Webman discards the fractional part, which resulted in a 0.9°C lag in the readings. The original sampling rate was once every 3 seconds, but I improved this to 1Hz within the main loop of the Fan Control.

A tip before installing any fan control plugin: have you ensured good pressure between the heatsink and the Cell BE and RSX processors? Did you use some kind of shim or spacer behind the board before tightening the clamps? This is important, regardless of whether or not you've performed a "delid."
With my fan control setup, the fan starts at 20% speed during a cold boot
then adjusts based on the temperature of the third sensor (the SB/Southbridge sensor).

Generally, with an ambient temperature between 24°C and 26°C, I see fan speeds of 24% 26% during light workloads, and 28% 31% sometimes reaching 32% or 33% during demanding gameplay. These figures come from my own tests on a CHECHA00 model.


<img width="3508" height="3688" alt="Dtools_AutoFan" src="https://github.com/user-attachments/assets/5c99ef47-f147-4cba-a218-a6b7ed44d1b2" />


<img width="1867" height="1649" alt="AutoFan_Logs" src="https://github.com/user-attachments/assets/dfeab4a0-bffb-4c1e-8615-79884db1b35f" />



Rigorous management of RAM usage is vital because the console lacks virtual memory (swap); if an .sprx file exhausts this small allocation, any native system action, such as opening the XMB while in-game or displaying a trophy, will fail, causing the console to freeze instantly.


The PS3 has 256 MB of main RAM (XDR), but while a game is running, only about 2.5 MB (~1%) remains accessible to the VSH for .sprx plugins (it is prudent to leave a margin of ~10%, or 256 KB, free, leaving approximately 2.25 MB of usable space).

In general, careful PS3 owners know they need to use some form of temperature management; many use Webman (though many, unaware of the consequences, install multiple plugins, which consumes the console's limited memory). My Fan Control project will evolve into a modular design that uses as little RAM as possible, around 220 KB for the Fan Control itself.

<img width="762" height="469" alt="Auto_Fan_Scr1" src="https://github.com/user-attachments/assets/685f8f12-e38d-4bce-8583-afa074626601" />

The PS2 mode clock speed is calculated automatically based on the target temperature set in the interface; you can edit it if you wish.

If you would like to have different overclock settings for each game, you can use the "Per-game Clock" feature. I have removed the configuration screen as a safety precaution... only modify this if you know what you are doing.
The file is located at: /dev_hdd0/plugins/LOG_TEMP/AUTOFAN_CLOCKS.txt
Whenever you launch a game, it records a line containing the current clock speeds set for (GPU in-game) and (VRAM in-game)—refer to the configuration screen mentioned above.

The file follows this format:
c.BLES00481=450;700;STREET FIGHTER Ⅳ

c.BCUS98174=400;725;The Last of Us™
c.BCUS98232=450;700;God of War: Ascension
c.BCES00006=450;700;MotorStorm™
c.BCUS99247=450;700;Gran Turismo®6
c.BCUS98229=450;700;God Of War® Collection
c.BLUS31146=450;700;Deadpool
c.BLUS30405=450;700;Dantes Inferno™
c.BLUS30978=450;650;Batman: Arkham City™
c.BLUS31183=450;700;Rayman® Legends
c.BLUS30557=450;700;Max Payne 3
c.BLUS31141=450;700;Call of Duty®: Black O
c.PS1=450;700;modo PS1
c.PS2=450;700;modo PS2

You can edit GPU-clock and VRAM-clock and save the file. When you click the [SAVE] button in the webman, it will re-enable the file.

You can choose between 4 fan control options, each with a different algorithm.


FLC – Fuzzy Logic Control: Simply put, an algorithm widely used in data center cooling systems.

PID – Proportional-Integral-Derivative: Used in Linux servers.

PLI – Piecewise Linear Interpolation: Utilizes your console's original Syscon Duty tables, interpolated based on the temperature "target" value selected in the interface.

TSM – Thermal State Machine: Systematic and methodical; it performs the fewest fan speed adjustments and reversals. It features a more complex logic, which required the most development time, and includes code that has persisted across several versions.


How to install:

1 - If you are currently using the "Full" version of webMAN, you can proceed with this version; you may download and install webMAN MOD 1.47.50e.
2 - Check the webMAN installation on your console by looking at this file: /dev_hdd0/boot_plugins.txt
/dev_hdd0/plugins/webftp_server_full.sprx
3 - Download the file from the sprx/webftp_server_full.sprx path in this repository and keep it handy.

ATTENTION

If your boot_plugins.txt file contains /dev_hdd0/plugins/webftp_server.sprx,
you must rename it (or update the entry) on your console to /dev_hdd0/plugins/webftp_server_full.sprx,
OR you can simply rename the webftp_server_full.sprx binary file to webftp_server.sprx.
Keep a fresh copy of the webMAN MOD 1.47.50e installer on hand in case you wish to revert to the original version.
Restart your console and test the fork.

Test console:

Hardware: CECHA00 - COK14 - CEL90 - RSX90/B03
MULLION - CXR713 - SYS201 - K1



Read carefully and see how to install it in the [Discussions]([https://github.com](https://github.com/amaralhdaniel/Dtools-AutoFan/discussions/1)) section. If all of this is too new for you, leave your question in [Discussions]([https://github.com](https://github.com/amaralhdaniel/Dtools-AutoFan/discussions/1)) or ask someone for help.






Thank you to the PSL1GHT / ps3dev revitalization team..  especially bucanero and everyone else involved in the revival of ps3dev / PSL1GHT. The return of updated toolchains, pre-compiled versions, and active PRX support to the PS3 homebrew ecosystem makes a real difference.


Thanks also to the RPCS3 PS3 emulator team  (Nekotekina, kd-11. elad335)


ps3-DTOOLS AutoFan is currently being used in initial tests for the upcoming modular-based build.


- Pre-compiled Linux toolchains:


These allow for preliminary checks on the PowerPC architecture within Linux containers or WSL, eliminating the need to compile GCC from scratch.


- Native PRX and prxgen support:


Strengthens the initial validation of PRX file layouts, NIDs, and 8-byte function descriptors.


- A clean workflow for GameOS .pkg files:


Provides a 100% open-source, actively maintained path for our standalone installer (`EBOOT.BIN`).


- Modernized testing environment:


Enables the update of our lightweight PRX-loading test system, removing the dependency on obsolete toolchains from 2013.


I am based in Brazil and have been working on this solo for some time; I humbly offer what I have developed for your review.

(100% open source / contains no Sony code)


- Utilization of the RPCS3 emulator.


- CI executor for PRX (via RPCS3 HLE, no firmware required):


Performs automated tests (smoke tests) for `sys_prx_load_module (480)` and `start_prepare (481)` on `.prx`/`.sprx` binaries, using the RPCS3 AppImage and control via the HLE library (`g_prx_list`). It does not require `dev_flash` and is ready for use in GitHub Actions.


- Static auditor for PPU64 / PRX / FSELF (written entirely in Python):


A script with no external dependencies (which unpacks FSELF files starting from offset 0x8000) capable of validating: 8-byte OPDs, 64 KB TOC limits, PT_SCE_PPURELA relocations, PPU64 stack frames (16-byte alignment + 288-byte "Red Zone"), LV2 64 KB page boundaries, and whitelists for safe VSH imports.


- ABI compatibility checker (PSL1GHT × RPCS3):


Extracts syscalls, NIDs, and structure layouts (LP64 / ATTRIBUTE_PRXPTR) from PSL1GHT headers and compares them against RPCS3's LV2/HLE source tables, aiming to identify discrepancies in signatures or sizes.


If any of these tools prove useful for `ps3dev` CI or PRX workflows, I would be happy to extract the core logic from our project and share it with the community. Thank you, once again, for keeping PS3 development alive!


Check out my project here on PSX-Place, in the PS3 Plugins section.


Best regards,

Daniel Amaral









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





<img width="2720" height="1530" alt="AutoFan_Diagram" src="https://github.com/user-attachments/assets/b1b66886-50a1-490c-bfe0-b788e75be25a" />


Coming soon: a modular build with optimized RAM usage. You won't need to keep everything loaded into RAM 100% of the time while playing—which risks causing freezes—since you'll only need the fan control (with an efficient algorithm) running. Other modules, such as FTP and the web server, will remain disabled by default, but you can enable them whenever you like via the VSH menu in the XMB. Stay tuned for updates—we'll be rolling them out regularly






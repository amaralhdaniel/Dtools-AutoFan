PlayStation 3 Fan Control and ("Per-game Overclock" ) (webman 1.47.50h Fork ) (last build update: 2026-12-15)


Dtools AutoFan is a non-destructive fork of webMAN MOD 1.47.50h.

The reading and practical application of the SB (Southbridge) sensor is a key differentiator.
The three sensors are read as floating-point values; however, Webman discards the fractional part, which resulted in a 0.9°C lag in the readings. The original sampling rate was once every 3 seconds, but I improved this to 1Hz within the main loop of the Fan Control.

A tip before installing any fan control plugin: have you ensured good pressure between the heatsink and the Cell BE and RSX processors? Did you use some kind of shim or spacer behind the board before tightening the clamps? This is important, regardless of whether or not you've performed a "delid."
With my fan control setup, the fan starts at 20% speed during a cold boot
then adjusts based on the temperature of the third sensor (the SB/Southbridge sensor).

Generally, with an ambient temperature between 24°C and 26°C, I see fan speeds of 24% 26% during light workloads, and 28% 31% sometimes reaching 32% or 33% during demanding gameplay. These figures come from my own tests on a CHECHA00 model.

Rigorous management is vital because the console lacks virtual memory (swap); if an .sprx file exhausts this small allocation, any native system action, such as opening the XMB while in-game or displaying a trophy, will fail, causing the console to freeze instantly.

The PS3 has 256 MB of main RAM (XDR), but while a game is running, only about 2.5 MB (~1%) remains accessible to the VSH for .sprx plugins (it is prudent to leave a margin of ~10%, or 256 KB, free, leaving approximately 2.25 MB of usable space).

In general, careful PS3 owners know they need to use some form of temperature management; many use Webman (though many, unaware of the consequences, install multiple plugins, which consumes the console's limited memory). My Fan Control project will evolve into a modular design that uses as little RAM as possible, around 220 KB for the Fan Control itself.

Coming soon: a modular build with optimized RAM usage. You won't need to keep everything loaded into RAM 100% of the time while playing—which risks causing freezes—since you'll only need the fan control (with an efficient algorithm) running. Other modules, such as FTP and the web server, will remain disabled by default, but you can enable them whenever you like via the VSH menu in the XMB. Stay tuned for updates—we'll be rolling them out regularly


Read carefully and see how to install it in the [Discussions]([https://github.com](https://github.com/amaralhdaniel/Dtools-AutoFan/discussions/1)) section. If all of this is too new for you, leave your question in [Discussions]([https://github.com](https://github.com/amaralhdaniel/Dtools-AutoFan/discussions/1)) or ask someone for help.

Dtools AutoFan is a non-destructive fork of webMAN MOD 1.47.50h,

Designed to replace the PlayStation 3's native thermal control with 4 Modular Thermal Control Engines, 1 Hz closed-loop architecture featuring high-resolution telemetry, hardware detection, and unified thermal protection.

The fork fully preserves the functional foundation of webMAN MOD (web server, FTP, ISO mounting, combos, and Cobra/PS3MAPI compatibility): out of the 15,537 files verified in the tree, 15,439 are identical to the original, 0 have been removed, 18 have been modified, and 79 new files have been added.

Sensing, Hardware, and Dynamic Baseline
Hardware identification at boot: combines IDPS with 100% read-only LV1 data (plat.id and RSX driver hvlog) to display the model, motherboard, actual lithography of the CELL/RSX, RSX revision (e.g., B03), and SYSCON architecture (MULLION / SHERWOOD), with support for manual overrides.
Southbridge and Soak: tracks chassis heating to inform the Variable Baseline (Fixed, SB Pure C2, SB + 20s C3, Boost), the Variable Target (SB), and initial alignment during warm/hot boots.
SYSCON DUT Tables (syscon_dut.h): provides the native fan-speed anchor for each motherboard, serving as a baseline and safety reference.

Thermal Protection, Threshold Guarding, and Unified Emergency Protocol

Threshold Guarding (afl_pat_guarda): validates PWM transitions and enforces a safe electrical ceiling of 65.1% (0xA6) during normal automatic operation, allowing up to 100% only during an emergency pre-cutoff state.

Universal Emergency Protocol (dfan_ebase.h / afl_emerg_passo): monitors temperature, rate of rise, fan-speed factor, and sensor health in any mode (AutoFan, Manual, or SYSCON). It automatically triggers a "black box" log, reverts control to the PID engine when necessary, and confirms thermal shutdown via a secondary direct reading and an `fsync` operation.

Sensor Fail-safe: applies a 30-second grace period per sensor; if one fails, control shifts to the other; if both fail, the system locks to a safe fan speed and displays an alert.

Telemetry, Diagnostics, and Secure Persistence
LOG_TEMP v3 (LOG_TEMP.txt): 47 columns at 1 Hz (temperatures with 8 decimal places; raw hex registers from syscalls 383 and 409; r60 derivatives; effective targets; internal controller flags; sb_c, fan_delta, and soak_pct). Features delta-based compression with aggregation of repeated rows (ms=N), RAM buffering, and automatic rotation at 2 MB.
Accumulated diagnostics (AUTOFAN_DIAG.txt / dfan_diag.h): logs sessions per engine, UI configuration changes, jump locks, resets, and emergency events, with a safe flush mechanism (avoiding the first 15 seconds of gameplay).
Unified, concurrent persistence: AUTOFAN_PRESETS.txt serves as the single source of truth (# @DEF, preset table, and # @P8CFG), protected by a recursive mutex (`afl_io_mtx` in `main.c`) and an `afl_salvando` lock during read/write operations.
VSH Popup (SELECT+START) and Combos: A compact 4–5 line popup displaying hardware, SYSCON, and CELL/RSX data (including deltas) and fan status. SELECT + UP/DOWN adjusts the target by 0.25°C (or 1.00°C when combined with R2), with context-awareness (XMB vs. Cell BE during gameplay). Manual clock control combos (SELECT + L2 + D-pad) pause the watchdog for the current scene.
Blocks LED blinking (via `led.h`, `mount.h`, `stealth.h`, `games_xml.h`) and suppresses version notifications at boot (`www_start.h`) as well as FPS activation alerts (`toggle_fps.h`).
Dedicated 1 Hz loop (`fanlite.h` + `afl_tick()` in `combos.h`).
Fractional reading of syscall 383 at a resolution of 1/256°C (for display). 0.01 °C resolution and fixed-point control (0.1% / precise PWM with no rounding, plus an offset of 1)
Independent targets for XMB, Cell BE (in-game), and RSX (in-game), with a tolerance of 0.25 °C per step; settings are saved in presets (AUTOFAN_PRESETS.txt)
Periodic Southbridge monitoring (via syscall 383, zone 0x14, every ~12 seconds), thermal soak calculation (soak_pct), dynamic floor, and variable target adjustment
"Purge" layer with a pre-boost phase upon launching games and a clean transition back to the XMB, featuring "bumpless" synchronization with the hardware PWM
Three distinct modes: Auto (SB) — calculated based on targets, lithography, XMB balance, and RSX thermal paste compensation — as well as Manual (0.1%) and SYSCON
Unified emergency safety system active across AutoFan, Manual, and SYSCON modes: automatic "black box" logging at 80 °C, pre-emptive throttling at 81.5 °C, system shutdown (confirmed by a second reading) at 83 °C, PID-based recovery, and error handling for one or two faulty sensors
Maintains global clock settings while allowing per-game clock configuration (via AUTOFAN_CLOCKS.txt, indexed by TitleID, PS1, or PS2), with a watchdog to prevent silent clock reversion
Unified configuration panel at /setup.ps3 (supporting partial saves without a full reload), an "Engine Setup" tab (P8), a status view at /cpursx.ps3 (displaying two lines of data and safety counters), an in-game overlay (triggered by SELECT+START), and the ability to suppress intrusive LED blinking and system popups

<img width="1867" height="1649" alt="Dtools_AutoFan_Logs" src="https://github.com/user-attachments/assets/669b50a8-393d-4248-9c2a-c61cb6d38321" />

<img width="762" height="469" alt="Auto_Fan_Scr1" src="https://github.com/user-attachments/assets/2d48a553-1f4b-4035-8af4-7efc6db6a520" />

The PS2 mode clock speed is calculated automatically based on the target temperature set in the interface; you can edit it if you wish.

If you would like to have different overclock settings for each game, you can use the "Per-game Clock" feature. I have removed the configuration screen as a safety precaution... only modify this if you know what you are doing.

The file is located at: /dev_hdd0/plugins/LOG_TEMP/AUTOFAN_CLOCKS.txt

Whenever you launch a game, it records a line containing the current clock speeds set for (GPU in-game) and (VRAM in-game)—refer to the configuration screen mentioned above.

The file follows this format:

# AUTOFAN_CLOCKS.txt - clock RSX/VRAM por jogo (ps3-DTOOLS Lite v5.6, checkbox Clock por jogo). Pode editar.
# c.CODIGO=rsx;vram;nome | rsx 300-1200 MHz (multiplo de 50), vram 300-1200 MHz (multiplo de 25) | c.PS1 e c.PS2: perfil unico
# Codigo repetido: vale a primeira linha. Jogo novo: o programa acrescenta a linha no fim com o clock em uso.
# embed_sha=EE8A8A35
c.BLES00481=450;700;STREET FIGHTER Ⅳ
c.BCUS98174=400;725;The Last of Us™
c.BCUS98232=450;700;God of War: Ascension
c.BCES00006=450;700;MotorStorm™
c.BCUS99247=450;700;Gran Turismo®6
c.BCES00757=400;700;Uncharted 2: Among Thie
c.PS1=450;700;modo PS1
c.BCUS98229=450;700;God Of War® Collection
c.PS2=450;700;modo PS2
c.BLUS31146=450;700;Deadpool
c.BLUS30405=450;700;Dantes Inferno™
c.BLUS30978=450;650;Batman: Arkham City™
c.BLUS31183=450;700;Rayman® Legends
c.BLUS30557=450;700;Max Payne 3
c.BLUS31141=450;700;Call of Duty®: Black O
c.BLUS31368=450;700;DuckTales: Remastered
c.BCUS98259=450;700;ICO™ and Shadow of th
c.BLES01807=450;700;Grand Theft Auto V
c.BLUS30976=450;700;Crysis®3
c.BLUS30591=450;700;Call of Duty®: Black O
c.BLES01128=450;700;Grand Theft Auto IV: Co
c.BLUS30074=450;700;Guitar Hero III: Legends of Rock
c.IRISMAN00=450;700;IRISMAN v4.91.2

You can edit GPU-clock and VRAM-clock and save the file. When you click the [SAVE] button in the webman, it will re-enable the file.



<img width="1722" height="1055" alt="02" src="https://github.com/user-attachments/assets/9c341af4-fbc6-44bb-8f64-7a86ca422576" />
<img width="3508" height="1459" alt="Gow_Asc_" src="https://github.com/user-attachments/assets/f4b1704f-6be5-4e6f-9de9-8f8523dd31bc" />
<img width="1280" height="960" alt="XMB" src="https://github.com/user-attachments/assets/0f2205ac-b235-47be-823d-7823e9fbafe4" />
<img width="3508" height="3688" alt="Gow_Asc" src="https://github.com/user-attachments/assets/70c2b760-8edc-4a60-a6bd-786683208f5c" />


<img width="2720" height="1530" alt="AutoFan_Diagram" src="https://github.com/user-attachments/assets/ece88f3e-b646-4ca4-868a-ea90b8eed581" />


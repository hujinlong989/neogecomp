# Arcade accuracy

Accuracy is Neogecomp's first priority. With every feature off, a game runs as the MVS board runs it: the same frames,
the same slowdown, the same sound, at the board's 59.19 Hz. Every feature that changes how a game plays, looks or is
controlled is opt-in ([CONTRIBUTING.md](../CONTRIBUTING.md)), and none of them adds input lag ([LAG.md](LAG.md)).

This page says what the games are checked against, how, and what the checks show.

## The reference: the MiSTer NeoGeo core, cycle by cycle

The board is checked against the [MiSTer NeoGeo core](https://github.com/MiSTer-devel/NeoGeo_MiSTer), simulated clock
by clock with Verilator: fx68k for the 68000, the core's LSPC2 video chip, NEO-C1, NEO-B1 and NEO-ZMC, the NEO-B1
watchdog, a T80 Z80, jotego's jt10 YM2610 and the cartridges' chips (NEO-SMA, NEO-CMC). The core is built from the
board's chips as they were measured and traced; it is a model of the board, not the board, but it can be run with
every byte of its memory read at every frame, which a real board cannot. MAME's rule is not the reference where it
differs from the core's.

The simulation is kept outside this repository (it carries the core's code under its own licences); nothing from it
goes into Neogecomp.

## How a game is compared

- **The same run.** The core and Neogecomp start from power-on with the same ROM set and get the same inputs on the
  same frames: the coin, the start, character select and a scripted fight of 6,000 to 10,000 frames.
- **Every frame's memory.** The 68000's 64 KB of work RAM is compared at the end of every frame. Work RAM holds the
  whole game: the random numbers, the fighters, the timers, the score. A run that parts from the core's shows here
  first, long before it shows on the screen.
- **The pictures.** Frames along the run are compared pixel for pixel, and the LSPC2's sprite lines are replayed on
  vornoff's LSPC model and compared line by line.
- **The sound.** The core's YM2610 output is recorded on the same run and set beside Neogecomp's.

When the two part, the first byte that differs is traced back to its cause, the cycle where the board and Neogecomp
did different things, and the board code is fixed to do what the core does. Matched this way so far:

- the cartridges' wait states, as the core's ROM list sets them: one on the cartridge's port (the KOFs '94, '97, '98 and
  2002), and KOF '94's on every word the 68000 reads from its program, its own code included;
- the NEO-B1 watchdog, and the reset it makes;
- the LSPC2's auto-animation counter (KOF '97's random numbers read it) and sprites taller than 32 tiles;
- when the 68000 takes an interrupt and how long its acknowledge takes, the reset's release, the Z80's start;
- the YM2610's timers, the SSG's volume curve and ADPCM-A's steps, as jt10 and jt49 have them;
- when the 68000 sees the Z80's reply (The Last Blade 2's fight parted at frame 1004 over 5 cycles of this);
- Garou's NEO-SMA random numbers, which step at every read of the cartridge's second bank, as the core has them
  (MAME steps them only at its two addresses, and Garou's first random choice goes another way).

## The results

Fight runs from power-on against the core:

| Game | Run | Result |
| --- | --- | --- |
| The King of Fighters '94 | 5,000 frames | in step to the end, every picture compared the same: 4,819 of 4,992 frames' work RAM the same, none differing for more than 4 frames in a row |
| The King of Fighters '95 | 5,000 frames | in step to the end, every picture compared the same: 4,880 of 4,992 frames' work RAM the same, none differing for more than 4 frames in a row |
| The King of Fighters '96 | 5,000 frames | in step to the end, every picture compared the same: 4,746 of 4,992 frames' work RAM the same, none differing for more than 7 frames in a row |
| The King of Fighters '97 | 10,000 frames | in step to the end |
| The King of Fighters '98 | fight run | in step to the end |
| The King of Fighters '99 | 5,000 frames | in step to the end, every picture compared the same: 4,847 of 4,992 frames' work RAM the same, none differing for more than 4 frames in a row |
| The King of Fighters 2000 | 5,000 frames | in step to the end: 4,749 of 4,992 frames' work RAM the same, none differing for more than 6 frames in a row; 19 of the 24 pictures compared the same and the other five but for the fix layer's last columns (36 to 38), where the simulator loses the tile banks as in KOF 2003's run |
| The King of Fighters 2001 | 5,000 frames | in step to the end, every picture compared the same: 4,586 of 4,992 frames' work RAM the same, none differing for more than 6 frames in a row |
| The King of Fighters 2002 | 6,000 frames | in step to the end, every picture compared the same |
| The King of Fighters 2003 | 5,000 frames | in step to the end: 4,807 of 4,992 frames' work RAM the same, none differing for more than 3 frames in a row; the 25 pictures compared the same but for two columns of the fix layer (36 and 37), where the simulator, not the core, loses the tile banks (it drops a write that runs past a register's end, of which a chip keeps the part that fits) |
| SNK vs. Capcom: SVC Chaos | 5,000 frames | in step to the end: 4,884 of 4,992 frames' work RAM the same, none differing for more than 3 frames in a row; the 25 pictures compared the same but for one tile of the fix layer's column 36, as KOF 2003's, where the simulator, not the core, loses the tile banks |
| Rage of the Dragons | 5,000 frames | in step to the end, every picture compared the same (25): 4,675 of 4,992 frames' work RAM the same (4,986 outside the 68000's stack), none differing for more than 3 frames in a row |
| The Last Blade | 5,000 frames | in step to the end, every picture compared the same (25): 4,885 of 4,992 frames' work RAM the same, none differing for more than 4 frames in a row |
| The Last Blade 2 | 6,000 frames | in step to the end: 5,548 of 5,992 frames' work RAM the same, none differing for more than 3 frames in a row |
| Garou: Mark of the Wolves | 6,000 frames | in step to the end |
| Waku Waku 7 | 6,000 frames | in step to the end |
| Breakers | 5,000 frames | in step to the end, every picture compared the same (16): 4,986 of 4,992 frames' work RAM the same, none differing for more than 2 frames in a row |
| Breakers Revenge | 6,000 frames | in step to the end |
| Power Instinct Matrimelee | fight run | checked against the core's run; its figures are still to be written up here |
| Samurai Shodown II | 6,000 frames | in step to the end, every picture compared the same: 5,691 of 5,992 frames' work RAM the same, none differing for more than 7 frames in a row (the stack and counters a frame apart) |
| Samurai Shodown V Special | 5,500 frames | in step to the end, every picture compared the same: 5,174 of 5,508 frames' work RAM the same, none differing for more than 3 frames in a row |
| Kizuna Encounter | 5,000 frames | in step to the end, every picture compared the same (25): 4,945 of 4,992 frames' work RAM the same, none differing for more than 4 frames in a row |
| Neo Turf Masters | 6,000 frames | in step to the end, every picture compared the same: 5,199 of 5,992 frames' work RAM the same, none differing for more than 6 frames in a row |
| Neo Drift Out: New Technology | 6,000 frames | in step to the end, every picture compared the same: 5,050 of 5,992 frames' work RAM the same, none differing for more than 6 frames in a row |
| Magical Drop III | 6,000 frames | in step to the end, every picture compared the same (30): outside the 68000's stack, 4,632 of 6,000 frames' work RAM the same, none differing for more than 9 frames in a row (below) |
| Twinkle Star Sprites | 6,000 frames | in step to the end, every picture compared the same (30): 5,947 of 5,992 frames' work RAM the same, none differing for more than 3 frames in a row |
| Metal Slug 2 | 6,000 frames | in step to the end, every picture compared the same (30): outside the 68000's stack, 5,888 of 5,992 frames' work RAM the same, none differing for more than 1 frame in a row |
| Metal Slug X | 6,000 frames | every picture compared the same (30); in step to frame 3,731 (3,435 of 3,723 frames' work RAM the same, none differing for more than 3 frames in a row, outside the 68000's stack, the register saves at 101000-10109F and the protection's counters at 10F00A-10F00D), then parted (below). The core has no Metal Slug X chip: the simulator was given one with the port's rules |
| Metal Slug 3 | 6,000 frames | in step to the end, every picture compared the same (30): outside the 68000's stack, 5,826 of 5,992 frames' work RAM the same, none differing for more than 4 frames in a row |
| Metal Slug 4 | 6,000 frames | in step to the end, every picture compared the same (30): outside the 68000's stack, 5,886 of 5,992 frames' work RAM the same, none differing for more than 2 frames in a row |
| Metal Slug 5 | 6,000 frames | in step to the end, every picture compared the same (30): outside the 68000's stack, 5,823 of 5,992 frames' work RAM the same, none differing for more than 2 frames in a row |
| Super Sidekicks | 3,400 frames | in step to the end into a match (the cup's first match from frame about 2,900): 3,330 of 3,392 frames' work RAM the same, none differing for more than 4 frames in a row, apart from the game's protection-chip check variables (100006, 100012-100013, 108C86-108C89, 10F2BA-10F2BD): the port's PRO-CT0 answers the game's four checks as it expects, but the core with the chip wired into the test bench as the core's own source has it fails them; the pictures were not compared |
| Super Sidekicks 2 | 3,100 frames | in step to the end into the cup's first match (from frame about 3,000): 2,923 of 3,092 frames' work RAM the same outside the BIOS's variables from 10F000 up, none differing for more than 3 frames in a row; the pictures were not compared |
| Super Sidekicks 3 | 2,600 frames | in step to the end through the boot, attract and menus (into the match at about frame 3,600 not reached): 2,558 of 2,592 frames' work RAM the same outside the BIOS's variables from 10F000 up, none differing for more than 3 frames in a row; the pictures were not compared |
| The Ultimate 11 | 2,600 frames | in step to the end through the boot, attract and menus (into the match at about frame 3,600 not reached): 2,544 of 2,592 frames' work RAM the same outside the BIOS's variables from 10F000 up, none differing for more than 1 frame in a row; the pictures were not compared |
| Ninja Combat | 3,000 frames | in step to the end, every picture compared the same (14): 2,991 of 2,992 frames' work RAM the same, the other four bytes for one frame in the boot (its cartridge waits a cycle on every read, ROMWAIT) |
| Ninja Commando | 3,000 frames | in step to the end, every picture compared the same (14): 2,875 of 2,992 frames' work RAM the same, and back in step after each difference (ROMWAIT, as Ninja Combat) |
| Ragnagard | 3,000 frames | in step to the end, every picture compared the same (14): 2,991 of 2,992 frames' work RAM the same |
| Voltage Fighter Gowcaizer | 3,000 frames | in step to the end, every picture compared the same (14): 2,991 of 2,992 frames' work RAM the same |
| 3 Count Bout | 3,000 frames | in step to the end, every picture compared the same (14): 2,990 of 2,992 frames' work RAM the same |
| Cyber-Lip | 3,000 frames | in step to the end, every picture compared the same (14): 2,968 of 2,992 frames' work RAM the same |
| Double Dragon | 3,000 frames | in step to the end: 2,790 of 2,992 frames' work RAM the same; 13 of the 14 pictures compared the same, the other off by less than the eye sees |
| Fight Fever | 3,000 frames | every picture compared the same (14), but its random numbers part at frame 772: 760 of 2,992 frames' work RAM the same, 20 to 30 bytes of its table of them differing from there (below) |
| Super Dodge Ball | 4,000 frames | in step to the end (3,987 of 4,000 frames' work RAM the same, none differing for more than a few frames in a row, outside the BIOS's variables from 10F000 up); the pictures were not compared |
| Blazing Star | 5,000 frames | in step to the end, every picture compared the same (25): outside the 68000's stack, 4,890 of 4,992 frames' work RAM the same, none differing for more than 5 frames in a row |
| Pulstar | 4,000 frames | in step to the end, every picture compared the same (7, with the fight presses: boot, attract, into stage 1 at frame 3,400 and play to 4,000): 4,063 of 4,065 frames' work RAM the same, none differing for more than 1 frame in a row (a plain cartridge: no chip, no PWAIT) |
| Andro Dunos | 3,000 frames | in step to the end into play and fighting, every picture compared the same (3 of 3 checked): 2,902 of 2,992 frames' work RAM the same, the others a byte or twelve for one frame in the boot, none in play |
| X-99 GP (version 0.1) | 2,600 frames | in step to the end (boot, title, choice of ship and 1,600 frames of the first race): 2,444 of 2,592 frames' work RAM the same outside the 68000's stack, none differing there for more than 13 frames in a row (tables caught half-written at the frame's end, as the game runs over a frame's time). 13 of the 25 pictures compared the same; the other 12 differ on 1 to 10 lines each (2 to 871 pixels), mostly the road's, which the game redraws line by line while the picture is drawn: a few cycles' difference in when an interrupt is taken moves such a line. That difference is still open |
| Project Z (version 1.0) | 2,600 and 4,200 frames | in step to the end of both runs (boot, opening and title; and Story, into stage 1 at frame 3,400 and play to the first ship lost), all 66 pictures compared the same: 2,571 of 2,592 and 4,159 of 4,192 frames' work RAM the same outside the 68000's stack, the others by one to four words, none differing there for more than 2 frames in a row (a plain cartridge: no chip, no PWAIT) |

Metal Slug X runs its protection on the time a frame leaves spare: its wait for the next frame steps a counter
(10F00C) once a pass and adds the raster line read then into another (10F00A), and the checks in the game's code run
only as the first carries over. The port finishes some frames' work about one pass (some 60 cycles) sooner than the
core, so from frame 307 its counters differ, its checks fall in other frames, and in the slowdown of an explosion
(frame 3,732) it takes a step two frames later than the core; from there the work RAM parts (the pictures compared
still the same). This is the 68000's timing within a frame, the same that leaves the hiccups below, made visible by
the game; it is open.

Fight Fever is the same: its random numbers come from a counter (1081C0) that steps by 7 with every pass of its wait for the
next frame, and once the port makes one pass more or fewer than the core, the table at 107400 is filled from another number.

"In step" means the two runs never part: the same random numbers, the same fight, the same rounds, from power-on to
the end of the run. Nothing builds up and nothing drifts.

What is left are one-frame hiccups that undo themselves. The 68000 still takes some interrupts a few cycles away from
where fx68k takes them, so at the moment the frame's memory is read, a byte or two can be caught a few instructions
apart. The Last Blade 2's fight run, measured on main with every frame of work RAM compared:

| Frames (5,992) | |
| --- | --- |
| Work RAM the same, byte for byte | 5,548 (92.6%) |
| A difference only in the 68000's stack, or the stack and the BIOS's scratch area | 385 (6.4%) |
| A difference in the game's own memory | 59 (1.0%) |

Every difference is gone again within 3 frames (364 of the 402 within 1 frame), and most are a single byte. Those
bytes are return addresses and work part way through being written: one to three frames later
the memory is the core's again. That is being worked on until every frame is the same.

Magical Drop III shows a larger one, not explained yet. A match's update takes it more than a frame, so the memory is
read part way through the work, and the port is then about 5,000 cycles further on than the core (the median of 1,096
frames; 6,366 at most; a frame is 202,752). It does not grow over the run, and both finish each update in the same
frame, so the pictures and the game are the same. A heavier moment that only just misses a frame on the board could
come out a frame early here.

## The translated code is the interpreter, exactly

Each game's 68000 and Z80 code (and the BIOS) is translated into C++ ahead of time; code the translation did not
reach runs in an interpreter. The translated code must give exactly what the interpreter gives:

- `tools/check68k.sh` steps both an instruction at a time (registers, flags, cycles, every write, and where the next
  interrupt lands), then runs a whole scripted fight of 20,000 frames in each and compares a hash of the whole board's
  state after every frame;
- `tools/checkz80.sh` does the same for the Z80;
- `tools/check_video.sh` compares the GPU's picture with the software renderer's;
- `tools/gate.sh` runs them all for every game before any change to the board, the translators or the frame loop.

## Compared with the common emulators

Not measured yet. Running MAME, FinalBurn Neo and Geolith through the same fight runs against the core, for a table
beside Neogecomp's, is [#20](https://github.com/tmcleroy/neogecomp/issues/20).

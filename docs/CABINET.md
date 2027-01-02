# Cabinets, frontends and the command line

How to start one game by itself (from a command, a shortcut, or a frontend such as LaunchBox), and how to run the
whole collection on a cabinet without a mouse.

## Start one game

Give the launcher program `--play` and the game's id ([the list](#game-ids)). The launcher's window does not open: the
game starts straight away, with the settings, controls and ROM set the launcher has for it.

| System | Command |
| --- | --- |
| Windows | `neogecomp-launcher.exe --play mslug` |
| macOS | `/Applications/Neogecomp.app/Contents/MacOS/neogecomp-launcher --play mslug` |
| Linux | `./neogecomp-launcher --play mslug` |

- **Open the launcher normally once first**, and show it your ROM folder. A game whose set it has not found says so
  instead of starting.
- **Full screen**: switch on Full screen on the launcher's Settings tab, or add `-- --fullscreen` to the command. What
  comes after `--` goes to the game: `neogecomp-launcher.exe --play mslug -- --fullscreen`.
- **Quitting the game ends the command too**, so a frontend comes back by itself. In a Windows batch file, use
  `start /wait "" neogecomp-launcher.exe --play mslug` to wait for it.
- In a frontend, add each game with `neogecomp-launcher.exe` as the program and `--play <id>` as its parameters.
- Start games this way, not with the game's own program (`mslug.exe`): that one does not have the launcher's
  settings unless it is told them.

## A cabinet without a frontend

The launcher can be the cabinet's menu. On its **Settings** tab, the **Start up** card has:

- **Open with the computer**: the launcher opens when you sign in.
- **Launcher full screen**.
- **Start a game**: one game, a random one, or a random favorite, started full screen as the launcher opens. Quitting it
  comes back to the launcher.
- **Restart and shut down**: adds both to the in-game menu (its System tab) and to the launcher.

## Arcade controls that are a keyboard

An encoder that the computer sees as a USB keyboard works. Set the game's controls to the keys it sends on the
launcher's **Controllers** page, for both players. The launcher and the in-game menu have keys of their own, which cannot
be changed, so the encoder has to send these as well:

| To | In the launcher | In a game's menu |
| --- | --- | --- |
| Move | arrows | arrows |
| Choose | Space or Enter | Space or Enter |
| Go back | Esc (to the tabs) | Backspace |
| Change tab | Esc, then left and right | up to the tabs, then left and right |
| Open or close the menu | | Esc or F1 (and Tab, if no control uses it) |

So a stick that sends the arrows, a button that sends Space or Enter and one that sends Esc are enough:

- **To leave a game**: Esc, up past the tabs to the row at the top of the menu, then **Quit game**, chosen twice (the
  second press confirms).
- **To close the launcher** (when it is full screen): Esc, then right past the last tab to the X.

An encoder that the computer sees as a gamepad needs nothing set for the menus: Start and Select (Back) together open
the in-game menu.

## Game ids

| Game | Id |
| --- | --- |
| 2020 Super Baseball | `2020bb` |
| 3 Count Bout | `3countb` |
| Aero Fighters 2 | `sonicwi2` |
| Aero Fighters 3 | `sonicwi3` |
| Aggressors of Dark Kombat | `aodk` |
| Alpha Mission II | `alpham2` |
| Andro Dunos | `androdun` |
| Art of Fighting | `aof` |
| Art of Fighting 2 | `aof2` |
| Art of Fighting 3 | `aof3` |
| Bakatonosama Mahjong Manyuuki | `bakatono` |
| Bang Bang Busters | `b2b` |
| Bang Bead | `bangbead` |
| Baseball Stars 2 | `bstars2` |
| Baseball Stars Professional | `bstars` |
| Battle Flip Shot | `flipshot` |
| Blazing Star | `blazstar` |
| Blue's Journey | `bjourney` |
| Breakers | `breakers` |
| Breakers Revenge | `breakrev` |
| Burning Fight | `burningf` |
| Captain Tomaday | `ctomaday` |
| Chibi Maruko-chan: Maruko Deluxe Quiz | `marukodq` |
| Crossed Swords II | `crswd2bl` |
| Crossed Swords | `crsword` |
| Cyber-Lip | `cyberlip` |
| Digger Man | `diggerma` |
| Double Dragon | `doubledr` |
| Eight Man | `eightman` |
| Far East of Eden: Kabuki Klash | `kabukikl` |
| Fight Fever | `fightfev` |
| Football Frenzy | `fbfrenzy` |
| Galaxy Fight: Universal Warriors | `galaxyfg` |
| Ganryu | `ganryu` |
| Garou: Mark of the Wolves | `garou` |
| Ghost Pilots | `gpilots` |
| Ghostlop | `ghostlop` |
| Golden Axe Neo Geo | `goldnaxeng` |
| Gururin | `gururin` |
| Idol Mahjong Final Romance 2 | `froman2b` |
| Ironclad | `ironclad` |
| Janshin Densetsu: Quest of Jongmaster | `janshin` |
| Jockey Grand Prix | `jockeygp` |
| Karnov's Revenge | `karnovr` |
| King of the Monsters 2 | `kotm2` |
| King of the Monsters | `kotm` |
| Kizuna Encounter | `kizuna` |
| Last Resort | `lresort` |
| League Bowling | `lbowling` |
| Legend of Success Joe | `legendos` |
| Magical Drop II | `magdrop2` |
| Magical Drop III | `magdrop3` |
| Magician Lord | `maglord` |
| Magician Lord: Again Changes from Hell | `maglordacfh` |
| Mahjong Kyo Retsuden | `mahretsu` |
| Metal Slug | `mslug` |
| Metal Slug 2 | `mslug2` |
| Metal Slug X | `mslugx` |
| Metal Slug 3 | `mslug3` |
| Metal Slug 4 | `mslug4` |
| Metal Slug 5 | `mslug5` |
| Minna-san no Okagesama Desu! Dai Sugoroku Taikai | `minasan` |
| Money Puzzle Exchanger | `miexchng` |
| Mutation Nation | `mutnat` |
| NAM-1975 | `nam1975` |
| Neo Bomberman | `neobombe` |
| Neo Drift Out: New Technology | `neodrift` |
| Neo Mr. Do! | `neomrdo` |
| Neo Turf Masters | `turfmast` |
| Neo Turf Masters Plus | `turfmastplus` |
| Neo-Geo Cup '98: The Road to the Victory | `neocup98` |
| Nightmare in the Dark | `nitd` |
| Ninja Combat | `ncombat` |
| Ninja Commando | `ncommand` |
| Ninja Master's | `ninjamas` |
| Over Top | `overtop` |
| Panic Bomber | `panicbom` |
| Pleasure Goal: 5 on 5 Mini Soccer | `pgoal` |
| Pochi and Nyaa | `pnyaa` |
| Pop 'n Bounce | `popbounc` |
| Power Instinct Matrimelee | `matrim` |
| Power Spikes II | `pspikes2` |
| Prehistoric Isle 2 | `preisle2` |
| Project Z | `projectz` |
| Pulstar | `pulstar` |
| Pulstar Aegis | `pulstarae` |
| Puzzle Bobble 2 | `pbobbl2n` |
| Puzzle Bobble | `pbobblen` |
| Puzzle De Pon! | `puzzledp` |
| Puzzle De Pon! R! | `puzzldpr` |
| Puzzled | `joyjoy` |
| Quiz Daisousa Sen: The Last Count Down | `quizdais` |
| Quiz King of Fighters | `quizkof` |
| Quiz King of Fighters (English) | `quizkofen` |
| Quiz Meitantei Neo & Geo: Quiz Daisousa Sen Part 2 | `quizdai2` |
| Ragnagard | `ragnagrd` |
| Riding Hero | `ridhero` |
| Robo Army | `roboarmy` |
| Samurai Shodown | `samsho` |
| Samurai Shodown (retranslation) | `samshomm` |
| Samurai Shodown II | `samsho2` |
| Samurai Shodown II (retranslation) | `samsho2mm` |
| Shin Samurai Spirits 2 X | `samsho2x` |
| Samurai Shodown III: Blades of Blood | `samsho3` |
| Samurai Shodown III (retranslation) | `samsho3mm` |
| Samurai Shodown IV: Amakusa's Revenge | `samsho4` |
| Samurai Shodown IV (retranslation) | `samsho4mm` |
| Samurai Shodown V | `samsho5` |
| Samurai Shodown V (X) | `samsho5x` |
| Samurai Shodown V Special | `samsh5sp` |
| Samurai Shodown V Special (retranslation) | `samsh5spmm` |
| Samurai Shodown V Perfect | `samsh5pf` |
| Savage Reign | `savagere` |
| Sengoku | `sengoku` |
| Sengoku 2 | `sengoku2` |
| Sengoku 2: Let There Be Blood | `sengoku2ltbb` |
| Sengoku 3 | `sengoku3` |
| Shock Troopers | `shocktro` |
| Shock Troopers: 2nd Squad | `shocktr2` |
| Shougi no Tatsujin: Master of Shougi | `moshougi` |
| Soccer Brawl | `socbrawl` |
| Spin Master | `spinmast` |
| Stakes Winner 2 | `stakwin2` |
| Stakes Winner | `stakwin` |
| Street Hoop | `strhoop` |
| Super Sidekicks | `ssideki` |
| Super Sidekicks 2 | `ssideki2` |
| Super Sidekicks 3 | `ssideki3` |
| Tecmo World Soccer '96 | `twsoc96` |
| The Irritating Maze | `irrmaze` |
| The Super Spy | `superspy` |
| The Ultimate 11 | `ssideki4` |
| Strikers 1945 Plus | `s1945p` |
| Super Dodge Ball | `sdodgeb` |
| The King of Fighters '94 | `kof94` |
| The King of Fighters '94: Team Edit Edition | `kof94te` |
| The King of Fighters '95 | `kof95` |
| The King of Fighters '96 | `kof96` |
| The King of Fighters '97 | `kof97` |
| King of Gladiator | `kog` |
| The King of Fighters '98 | `kof98` |
| The King of Fighters '99 | `kof99` |
| The King of Fighters 2000 | `kof2000` |
| The King of Fighters 2000 Plus | `kof2kpls` |
| The King of Fighters 2001 | `kof2001` |
| The King of Fighters 2001 Plus | `kf2k1pls` |
| The King of Fighters 2002 | `kof2002` |
| The King of Fighters 2002 Magic Plus II | `kf2k2mp2` |
| The King of Fighters 2003 | `kof2003` |
| The King of Fighters 2004 Ultra Plus | `kf2k3upl` |
| SNK vs. Capcom: SVC Chaos | `svc` |
| SNK vs. Capcom: SVC Chaos Plus | `svcplus` |
| SNK vs. Capcom: SVC Chaos Super Plus | `svcsplus` |
| Rage of the Dragons | `rotd` |
| The Last Blade | `lastblad` |
| The Last Blade (retranslation) | `lastbladmm` |
| The Last Blade 2 | `lastbld2` |
| The Last Blade 2 (retranslation) | `lastbld2mm` |
| Thrash Rally | `trally` |
| Top Hunter: Roddy & Cathy | `tophuntr` |
| Top Player's Golf | `tpgolf` |
| Treasure of the Caribbean | `totc` |
| Twinkle Star Sprites | `twinspri` |
| V-Liner | `vliner` |
| Viewpoint | `viewpoin` |
| Voltage Fighter Gowcaizer | `gowcaizr` |
| Waku Waku 7 | `wakuwak7` |
| Windjammers | `wjammers` |
| Windjammers: Endless Breeze | `wjammeb` |
| World Heroes 2 | `wh2` |
| World Heroes | `wh1` |
| World Heroes 2 Jet | `wh2j` |
| World Heroes Perfect | `whp` |
| X-99 GP | `x99gp` |
| Zed Blade | `zedblade` |
| Zintrick | `zintrckb` |
| Zupapa! | `zupapa` |

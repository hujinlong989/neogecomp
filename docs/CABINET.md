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
| Aero Fighters 2 | `sonicwi2` |
| Aero Fighters 3 | `sonicwi3` |
| Aggressors of Dark Kombat | `aodk` |
| Alpha Mission II | `alpham2` |
| Andro Dunos | `androdun` |
| Art of Fighting | `aof` |
| Art of Fighting 2 | `aof2` |
| Art of Fighting 3 | `aof3` |
| Bang Bead | `bangbead` |
| Baseball Stars 2 | `bstars2` |
| Baseball Stars Professional | `bstars` |
| Battle Flip Shot | `flipshot` |
| Blazing Star | `blazstar` |
| Breakers | `breakers` |
| Breakers Revenge | `breakrev` |
| Burning Fight | `burningf` |
| Double Dragon | `doubledr` |
| Far East of Eden: Kabuki Klash | `kabukikl` |
| Galaxy Fight: Universal Warriors | `galaxyfg` |
| Ganryu | `ganryu` |
| Garou: Mark of the Wolves | `garou` |
| Ghost Pilots | `gpilots` |
| Karnov's Revenge | `karnovr` |
| King of the Monsters 2 | `kotm2` |
| King of the Monsters | `kotm` |
| Kizuna Encounter | `kizuna` |
| Last Resort | `lresort` |
| Magical Drop III | `magdrop3` |
| Magician Lord | `maglord` |
| Metal Slug | `mslug` |
| Metal Slug 2 | `mslug2` |
| Metal Slug X | `mslugx` |
| Metal Slug 3 | `mslug3` |
| Metal Slug 4 | `mslug4` |
| Metal Slug 5 | `mslug5` |
| Money Puzzle Exchanger | `miexchng` |
| Mutation Nation | `mutnat` |
| NAM-1975 | `nam1975` |
| Neo Bomberman | `neobombe` |
| Neo Drift Out: New Technology | `neodrift` |
| Neo Mr. Do! | `neomrdo` |
| Neo Turf Masters | `turfmast` |
| Ninja Master's | `ninjamas` |
| Over Top | `overtop` |
| Pop 'n Bounce | `popbounc` |
| Power Instinct Matrimelee | `matrim` |
| Prehistoric Isle 2 | `preisle2` |
| Pulstar | `pulstar` |
| Puzzle Bobble 2 | `pbobbl2n` |
| Puzzle Bobble | `pbobblen` |
| Puzzle De Pon! | `puzzledp` |
| Robo Army | `roboarmy` |
| Samurai Shodown | `samsho` |
| Samurai Shodown II | `samsho2` |
| Samurai Shodown III: Blades of Blood | `samsho3` |
| Samurai Shodown IV: Amakusa's Revenge | `samsho4` |
| Samurai Shodown V | `samsho5` |
| Samurai Shodown V Special | `samsh5sp` |
| Savage Reign | `savagere` |
| Sengoku | `sengoku` |
| Sengoku 2 | `sengoku2` |
| Sengoku 3 | `sengoku3` |
| Shock Troopers | `shocktro` |
| Shock Troopers: 2nd Squad | `shocktr2` |
| Spin Master | `spinmast` |
| Street Hoop | `strhoop` |
| Super Sidekicks | `ssideki` |
| Super Sidekicks 2 | `ssideki2` |
| Super Sidekicks 3 | `ssideki3` |
| The Ultimate 11 | `ssideki4` |
| Strikers 1945 Plus | `s1945p` |
| Super Dodge Ball | `sdodgeb` |
| The King of Fighters '94 | `kof94` |
| The King of Fighters '94: Team Edit Edition | `kof94te` |
| The King of Fighters '95 | `kof95` |
| The King of Fighters '96 | `kof96` |
| The King of Fighters '97 | `kof97` |
| The King of Fighters '98 | `kof98` |
| The King of Fighters '99 | `kof99` |
| The King of Fighters 2000 | `kof2000` |
| The King of Fighters 2001 | `kof2001` |
| The King of Fighters 2002 | `kof2002` |
| The King of Fighters 2003 | `kof2003` |
| SNK vs. Capcom: SVC Chaos | `svc` |
| Rage of the Dragons | `rotd` |
| The Last Blade | `lastblad` |
| The Last Blade 2 | `lastbld2` |
| Top Hunter: Roddy & Cathy | `tophuntr` |
| Top Player's Golf | `tpgolf` |
| Twinkle Star Sprites | `twinspri` |
| Viewpoint | `viewpoin` |
| Waku Waku 7 | `wakuwak7` |
| Windjammers | `wjammers` |
| World Heroes 2 | `wh2` |
| World Heroes | `wh1` |
| World Heroes 2 Jet | `wh2j` |
| World Heroes Perfect | `whp` |
| Zed Blade | `zedblade` |

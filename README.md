# Hexen 360

Hexen: Beyond Heretic, and Deathkings of the Dark Citadel, on an RGH, JTAG or Bad Avatar Xbox 360, from
[Crispy Doom](https://github.com/fabiangreffrath/crispy-doom) 7.2's Hexen, built with
[xsdk](https://github.com/xenosworks/xsdk) and [SDL-xenon](https://github.com/xenosworks/SDL-xenon): true widescreen,
double resolution (640x400), an uncapped frame rate and Crispy's other options, on the 360 controller.

It's Heretic 360 0.8.4's port, the same Xbox 360 layer and the same changes, on Hexen's code: the controller with
remappable buttons, the Controller, Button Layout and Display menus, vibration, the console's keyboard for naming
saves, the Guide pausing the game, the map on the controller, quick save and load on any button, the developer cheat
menu, the INFO controls page, the version on the title screen, the WAD read into memory and the log written by its own
thread.

You need your own `hexen.wad` (v1.1). It isn't included. Put `hexdd.wad` (Deathkings of the Dark Citadel) beside it
and New Game asks which to play.

## Screenshots

These were taken from the same v0.1 code running on a PC (in a test harness that draws the frames to files), since
the 360 can't save screenshots itself. On the console the game looks the same.

| | |
|---|---|
| ![Title screen](screenshots/01-title-screen.png) | ![Episode choice](screenshots/02-episode-deathkings.png) |
| Title screen, with the version in the corner | New Game, with `hexdd.wad` beside `hexen.wad` |
| ![MAP01](screenshots/03-map01-widescreen.png) | ![MAP02](screenshots/04-map02-widescreen.png) |
| Winnowing Hall in widescreen, high resolution | Seven Portals |
| ![Default controls](screenshots/05-info-controls.png) | ![Controller menu](screenshots/06-controller-menu.png) |
| The INFO page's default controls | Options > Controller |
| ![Button layout](screenshots/07-button-layout.png) | ![Cheat menu](screenshots/08-cheat-menu.png) |
| Options > Button Layout | The developer cheat menu |

Hexen's graphics are from your own `hexen.wad`, copyright Raven Software and id Software.

## Download

Each release on the [Releases page](https://github.com/owl8319-source/hexen360/releases) has a ready-built
`hexen.xex` and `NOTICES.md`. To build it yourself instead, see below.

## Building (WSL Debian)

With xsdk built at `~/xsdk` and SDL-xenon built at `~/SDL-xenon/build-xsdk` (as for Heretic 360), from this folder:

```
./build.sh
```

That makes `build/hexen.xex`.

## Installing

Put `hexen.xex`, `NOTICES.md` and your `hexen.wad` (and `hexdd.wad`, if you have it) in one folder on the console,
such as `Hdd1:\Homebrew\Hexen\`. From PowerShell, with the console's address and Aurora's FTP login:

```
curl.exe -T \\wsl.localhost\Debian\home\<you>\hexen360\build\hexen.xex --ftp-create-dirs ftp://<console>/Hdd1/Homebrew/Hexen/ --user '<user>:<password>'
curl.exe -T C:\path\to\hexen.wad ftp://<console>/Hdd1/Homebrew/Hexen/ --user '<user>:<password>'
```

Launch `hexen.xex` from Aurora's file browser. The settings (`hexen.cfg`, `crispy-hexen.cfg`) and the log,
`hexen.log`, are written beside it; the saves go in a `hexndata` folder beside it, as Hexen keeps them (`hex<n>.hxs`
and a file for each map of the hub, `hex<n><map>.hxs`):

```
curl.exe ftp://<console>/Hdd1/Homebrew/Hexen/hexen.log --user '<user>:<password>'
```

## Controls

| In the game | | In the menus | |
|---|---|---|---|
| Left stick | move and strafe | Left stick or D-pad | choose; left / right change an option |
| Right stick | turn and look up or down | A | select (yes, on a question) |
| RT | fire | B | back (no, on a question) |
| LT | use (doors, switches) | Start | open the menu |
| A | jump | LB / RB | previous / next page (saves, Crispness) |
| LB / RB | previous / next weapon | **On the map** | |
| D-pad left / right | move through the inventory | LB / RB | zoom out / in |
| D-pad up or X | use the chosen artifact | Right stick click | follow the player, or not |
| Y / B | fly up / down (Wings of Wrath) | Left stick | scroll the map, when not following |
| Left stick click | walk (or run, with always run off) | | |
| Right stick click | centre the view, stop flying | | |
| Back | map | | |
| Start | menu | | |

That's the layout as the game starts. It's Heretic 360's, but for A: Hexen always has jumping, so A jumps (in Heretic
360 it uses, or jumps with Crispness' jumping on), and the `usejump` action isn't needed. **Options > Button Layout**
gives any button but Start another action (left / right to change one; Start always opens the menu), or set them in
`crispy-hexen.cfg` as `joystick_button_<button> "<action>"`, the buttons being `a b x y lb rb lt rt back lstick rstick
dpad_up dpad_down dpad_left dpad_right` and the actions `none fire use jump speed prevweapon nextweapon invleft
invright useitem flyup flydown center map menu quicksave quickload` (`speed` walks, or runs with always run off).
`quicksave` and `quickload` work as F6 and F9 do on a PC: the first time, they open the save or load screen to choose
the slot; after that they ask before saving to it or loading it again (A for yes, B for no). A name that isn't an
action is noted in `hexen.log` and the button keeps its default. The menus' buttons, the map's (LB / RB, the right
stick's click) and the developer menu's combination stay as they are.

**Options > Controller** sets the turn and look speeds, the sticks' dead zone, **invert Y axis**, **always run** (on
as the game starts; push the stick part way, or click it, to walk) and **vibration** (each class's weapons kick as hard
as they hit, getting hurt shakes harder the harder the hit, picking things up buzzes).

Naming a save opens the console's own keyboard, Hexen's usual name in it to start with (`HUB 1.1, FIGHTR`). If it
can't open (with no profile signed in, it may not), A saves under the name shown. Opening the Guide during a level
opens the game's menu, which pauses the game.

The main menu's INFO shows these controls on a picture of the controller, then Raven's credits, in place of the PC's
two keyboard pages. The controller picture is Alphathon's "360 controller.svg" from Wikimedia Commons (CC BY-SA 3.0),
changed a little; see `art/README.md`.

### Developer cheat menu

Hold **LB + RB + Back** for about a second during a level. The game pauses and a small menu opens over it with seven
cheats, which work on every skill level: Heretic 360's five, and two for Hexen's artifacts and puzzles.

| Cheat | Same as typing |
|---|---|
| God Mode (on / off) | `satan` |
| All Keys | `locksmith` |
| All Weapons, Armor and Mana | `nra` |
| All Artifacts | `indiana` |
| All Puzzle Items | `sherlock` |
| Kill Every Monster | `butcher` |
| Frame-Rate Counter (on / off) | `showfps` (Crispy's) |

D-pad or left stick chooses, A selects, B closes. It isn't in the main menu or the options.

## Display

**Options > Display** has **brightness** (Crispy's 18 levels, -4 to 4; 0, the default, is the original's) and
**picture size**, 80% to 100% of the screen, for a TV that cuts off the picture's edges (overscan). The picture is
shrunk evenly in the middle of the screen, with black around it, so nothing is stretched. Both are saved, as
`crispy_gamma` and `display_size`.

Crispy's options are under **Options > Crispness**, as in Crispy Hexen on a PC: high resolution (on as Crispy starts,
640x400), aspect ratio (match screen: true widescreen), uncapped frame rate, smooth pixel scaling, brightmaps, smooth
lighting, translucency, freelook, the crosshair and more.

The game is always drawn the right shape (Hexen's 200 lines shown as 240, as on a PC's 4:3 monitor). On a widescreen
TV it's drawn on a 1280x720 display, scaled to the console's output. On a 4:3 screen (a CRT, or the dashboard's display
set to normal rather than widescreen) it's drawn on the console's own 640x480 display, which fills the screen, and
**match screen** gives a 4:3 picture there; the other aspect ratios still show with black bars, as they would on a 4:3
monitor. `hexen.log` says which: `display: 640x480, for a 4:3 screen at 640x480`.

## CD music

Hexen came on CD with its music on the disc as audio tracks, recorded from a Roland Sound Canvas. Rip the tracks from
your own disc to OGG Vorbis (or MP3), put them in a `music` folder beside `hexen.xex`, and turn on **Options > More >
Music: CD**:

```
Hdd1:\Homebrew\Hexen\
    hexen.xex
    hexen.wad
    music\
        track02.ogg
        track03.ogg
        ...
        track22.ogg
```

The files are named by the disc's own track numbers, starting at **track02**: track 1 is the disc's data. Some rippers
number the audio tracks from 1; if yours did, rename each file one up (the log says so when it finds a track 1 and no
track 2). `Track 02.ogg`, `track_2.mp3` and the like are found too, in any case.

- **Which track plays where** is Hexen's own choice, from its MAPINFO: each map has its track, and so do the title,
  the intermission between hubs and the finales. The disc doesn't hold every song, so some maps share a track, as they
  did on a PC.
- **A track with no file**, or a file the game can't play, plays that song as AdLib instead, so a partial rip still
  has music everywhere.
- **OGG loops cleanly;** MP3 leaves a short gap where each song starts again (MP3 encoders pad the start and end), so
  OGG (quality 6 or so) is the better choice. Any sample rate and mono or stereo play; the game makes them 48 kHz.
- **Music volume** works on the CD tracks as on the AdLib music, and the setting changes as the game runs. It's kept
  in `crispy-hexen.cfg` as `music_cd`.
- **Deathkings' CD tracks don't match its maps' songs:** its MAPINFO's track numbers were never matched to its music,
  so with CD music on, its maps play other songs than their AdLib ones, as on a PC.
- `hexen.log` names each track as it starts (`cdmus: track 13, music/track13.ogg, ...`) and each song that plays as
  AdLib for want of a file.

The folder is listed once, when CD music is first turned on, so a missing track never waits on the hard drive. Each
track is read whole and decoded on a thread of its own on another core, a little ahead of the sound mixer: the game
never waits on the drive or the decoder.

## What this version does and doesn't do yet

- **Does:** Hexen and Deathkings with Crispy's options; sound effects; music, as Hexen sounded on a Sound Blaster
  (AdLib OPL, emulated by Nuked OPL3), or the CD's tracks from your own rip; the controller; settings, saves and hubs; a
  developer cheat menu.
- **Not yet:** Hexen's 640x480 startup screen (the game starts straight to the title, as with `-nograph` on a PC); an
  icon for Aurora (xsdk's `.xex` packer can't put one in yet).

## Layout

- `src/` is Crispy Doom 7.2's code, the files Hexen needs. Hexen has no Dehacked, so `deh_main.c` and the rest of it
  are left out, as Crispy Doom's own Hexen build leaves them out.
- `art/` holds the controller picture for the INFO page (`360_controller.svg`, CC BY-SA 3.0; its credit is in
  `art/README.md`).
- `tools/` has `make_controls_art.py`, which turns that picture into `src/hexen/info360_art.h` in Hexen's palette
  (needs Python 3, Pillow and `rsvg-convert`).
- `opl/` is Crispy Doom's OPL library, for the music: the chip (Nuked OPL3, `opl3.c`) and its timing.
- `xenon/` is the Xbox 360's side, Heretic 360 0.8.4's: video through xsdk's GPU layer (`i_video.c`, `blit.vert`,
  `blit.frag`), the controller (vibration too) and sound through SDL3 (`i_joystick.c`, `i_sound.c`), the console's
  keyboard and Guide through xsdk's XAM calls (`i_xam.c`, `i_joystick.c`), the timer, system and start (`i_timer.c`,
  `i_system.c`, `i_main.c`), headers that replace Crispy Doom's SDL2 ones, and stubs for what's left out (`stubs.c`:
  networking, the text-mode startup screen, the exit screen, and for Hexen its 640x480 startup screen). For Hexen's CD
  music, `i_cdmus.c` plays the ripped tracks, through the decoders in `cdmus_decode.c`.
- `third_party/` has the CD music's decoders, each one file: stb_vorbis (OGG Vorbis, v1.25) and dr_mp3 (MP3, v0.7.4),
  both public domain.
  `opl_xsdk.c` runs the music's OPL chip inside the sound mixer.

### What changed in Crispy Doom's code

All under the `HEXEN360` define. The shared files (`src/*.c`, `opl/`) have Heretic 360's changes, unchanged:

- `src/m_config.c`: the settings beside the `.xex`; `display_size`, `joystick_dead_zone`, `joystick_always_run`,
  `joystick_vibration`, the `joystick_button_<button>` actions and `music_cd`, kept in `crispy-hexen.cfg`.
- `src/i_cdmus.h`: `I_CDMusPlayLoop` and `I_CDMusIsPlaying`, for the CD music's files (`xenon/i_cdmus.c`).
- `src/aes_prng.c`, `src/midifile.c`: SDL3's byte swapping names; `MIDI_LoadMemory` reads a song from memory.
- `src/w_file.c`: `W_OpenFile` reads the whole WAD into memory first (`xenon/w_file_memory.c`).
- `src/i_oplmusic.c`: songs converted and read in memory; `src/m_misc.c`: temporary files in `game:`.
- `src/i_video.h`: `display_size`; `opl/opl.c`, `opl/opl_internal.h`: SDL3's mutexes, the `opl_xsdk` driver.

Hexen's own code (`src/hexen/`), with Heretic 360's changes made the Hexen way:

- `h2_main.c`: the cheat menu takes events first and draws last; the PAUSED graphic hides under it; `PageDrawer`
  shows the version on the title screen.
- `mn_menu.c`: the Controller menu in place of the mouse menu; Options has Button Layout and Display (and sits 15
  pixels higher for its seventh item); the status bar is drawn whole each frame a menu is up (`SB_state`); the save
  and load screens' names are read at startup and when the page changes, from one listing of the save folder, each
  save's time read with its name; the console's keyboard names saves (`xenon/i_xam.c`); the bumpers turn the save and
  Crispness pages, and the save screen says LB / RB; quick save and quick load on any button; INFO's first page is the
  controls page; Options > More has Music, AdLib or CD; `MN_JumpingOn` (always, in Hexen), `MN_SystemUIOpened`.
- `sv_save.c` (Hexen's own, for its hubs): clearing and copying a save slot lists the save folder once for the slot's
  map files, rather than looking for each of the 99 a slot may have. Hexen does that as each map starts, as games are
  saved and as they're loaded, and on the console each file looked for and not found can wait on the hard drive.
- `s_sound.c`: CD music from files when `music_cd` is on; a track with no file, or one that can't play, plays the
  song as AdLib instead; the player loops the tracks, not Hexen's timer; `S_SetCDMusic` turns CD music on or off as the
  game runs, playing the song again the new way; pausing and the music volume work on both.
- `g_game.c`: logs how long each level takes to load; includes `<math.h>`.
- `am_map.c`: the map's controller buttons and scrolling.
- `p_inter.c`, `p_pspr.c`: vibration when hurt, picking up (wherever the screen flashes for it) and firing (by class
  and weapon).
- `sb_bar.c`: `SB_DevCheat` runs the typed cheats' own functions for the cheat menu; `SB_DevTickerOn`.
- `h2def.h`: declares the cheat menu, those two, the controls page and the menu's controller calls.
- `devmenu.c` (new): the developer cheat menu, drawn above Hexen's taller status bar.
- `info360.c` (new): the INFO controls page; its controller picture, `info360_art.h`, made in Hexen's palette by
  `tools/make_controls_art.py`.

Jumping needs nothing added: Hexen has it, carried in the ticcmd's `arti` (`AFLAG_JUMP`), which Heretic 360 copied.

## Changes

- **0.2:** 4:3 screens: a CRT at 480p, or any screen the dashboard calls normal rather than widescreen, gets the
  console's own 640x480 display, which fills it, and match screen draws a 4:3 picture there. Before, the 16:9 frame
  was letterboxed on such a screen, and with the aspect ratio off the picture had black bars on every side. CD music: the tracks of Hexen's CD, ripped to OGG or MP3 files in a `music` folder, in place of the AdLib
  music (Options > More > Music), any song without a file playing as AdLib. It was played through on a PC (each kind
  of file, the loops, the setting switched as the game runs, a missing file and one that isn't audio); it hasn't run
  on a console yet.
- **0.1:** first version: Crispy Doom 7.2's Hexen with Heretic 360 0.8.4's port and changes, and Deathkings from the
  New Game menu when `hexdd.wad` is beside `hexen.wad`.

## Licence

GPL 2 or later, as Crispy Doom and Chocolate Doom (`COPYING.md`). `NOTICES.md` has every notice a built `hexen.xex`
carries (xsdk, SDL, the controller picture); it goes beside the `.xex` in a release. Hexen's WADs are id Software and
Raven Software's, not covered. The controller picture (`art/360_controller.svg` and `src/hexen/info360_art.h`) is CC
BY-SA 3.0, after Alphathon; see `art/README.md`.

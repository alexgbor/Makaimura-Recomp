# Changelog

What changes from one version to the next, for players. The version is set in `CMakeLists.txt` (the menu shows it);
`tools/make_release.ps1` takes it from there and wants its section here.

## v0.5.0 (2026-12-08)

- **Achievements**: 24 of them, earned as the game is played: each area cleared, the illusion and the true end,
  the cross (and the shame of reaching area 6's end without it), one credit for the 1st loop and for both, an area
  and the whole 1st loop without dying, an area cleared in Arthur's boxers, the magician's frog, areas 1-5 with the
  lance alone, all 5 weapons in one game, a Red Arremer beaten, the 1st loop at the hardest difficulty, an extra
  life, 100,000, 500,000 and 1,000,000 points. Each one shows for 4 seconds over the right side panel with a short
  jingle (over the picture's bottom without panels); the menu's ACHIEVEMENTS page lists them with each one's goal
  and date, kept in makaimura.achievements. Only a game played from its start counts: not one a state was loaded
  into (a practice either), nor a replay. The game itself runs exactly as before.

## v0.4.1 (2026-11-27)

- **A speedrun timer** in the left side panel: a game's time from the START that begins it, counted in the
  board's own frames (59.637 a second), so the slowdown is in it as on the arcade and a pause, the menu or a hitch
  of the computer are not; a replay gives the same time to the hundredth. The menu's SPEEDRUN page chooses where a
  run ends: the hit that beats Astaroth in the 1st loop, in the 2nd (the ending: the default), or never (on to the
  game over); TIMER turns the panel's section off. A game over, a reset or a loaded state ends the run.

## v0.4.0 (2026-11-26)

- **F12 records a video ready to share**: an MP4 of what the window shows, the CRT look included, with the side
  panels when they are on (16:9 at 2560 x 1440), at the board's own 59.637 frames a second. Around a megabyte or
  three a second instead of the ten of before, and at 1440p YouTube keeps the pixels sharp. Windows encodes it
  with its own encoders (the graphics card's when it has one); nothing else to install.
- PICTURE AND SOUND > RECORDING: VIDEO 1440P (the default), VIDEO 1080P (smaller files) or BOARD AVI (the board's
  own 256 x 224 picture and sound, uncompressed, as F12 recorded until now).
- **A Linux package** (`-linux-x86_64.tar.gz`): x86-64, glibc 2.35 or newer (Ubuntu 22.04, Debian 12, Fedora 36,
  SteamOS 3 and later), X11 or Wayland, its own SDL2 inside. It updates itself as the Windows one does. Its videos
  are encoded by ffmpeg, which the system's packages install.

## v0.3.0 (2026-11-24)

- **The game runs on its program decompiled into readable C again**, now that every one of its functions has
  been checked on its own against the original program (from over a million states each way, besides every test
  playing the same as MAME's frame for frame, picture for picture and sample for sample). It plays exactly as
  v0.2.3. Every function and variable of the program has its name; the C is made from your own ROM set (see the
  project's README: "Reading the game's code").
- **Save states made by v0.2.3 can't be loaded** (the game says "A STATE OF THE TRANSLATED PROGRAM"), nor the
  replays that start from one: save again. The practice areas' starts are made again by themselves the first time
  each one is chosen. High scores and the settings are kept.

## v0.2.3 (2026-11-23)

- **The game runs on the translation again** (the original program translated an instruction at a time, each one
  checked against MAME's), not on the readable C that v0.2.0-v0.2.2 used. New tests found two places where the
  readable C was not the arcade's: **Satan** (at the top of stages 4 and 5) did not go on as he should once he
  appeared, and the stage 3 scene of v0.2.2's fix. Both are fixed in the readable C, which will be the game again
  once every one of its functions has been checked against the original program, not only the parts the tests play.
- **Your save states, scores, replays and settings are kept:** states saved by v0.2.0-v0.2.2 load as before.

## v0.2.2 (2026-11-23)

- **Fixed: stage 3 after its midway point.** Starting there again (after losing a life past the midway point), a
  small block of the background was drawn blank for about a second where the arcade draws some odd tiles: the
  original program reads them from a part of its memory the C version did not fill the same way. Now it does, and
  that scene is the same as the arcade's again. Nothing else changes; save states, scores and settings are kept.

## v0.2.1 (2026-11-22)

- **PRACTICE, set up:** choose the area (now 1-7: the last room too), the loop, Arthur's weapon (lance, dagger,
  torch, axe, cross) and his lives, then START. The first time an area is chosen it is prepared unseen, with how
  far it is on the screen (no more the whole opening flashing past at full speed); from then on it starts at once.
  The areas' starts kept by earlier versions (`states/practice-N-...`) are no longer used and can be deleted.
- **The cross is called the cross** (in the side panel too), as in this Japanese game: the western releases made it
  a shield.

## v0.2.0 (2026-11-22)

- **The game is now its program decompiled into readable C:** the same 6809 program, now as C functions with
  their own variables rather than an instruction at a time. It plays exactly as before: checked against the
  reference at every frame of every test (both modes, both loops, every stage, the ending, the test mode),
  picture for picture and sample for sample.
- **Save states from v0.1.x can't be loaded** (the game says "A STATE OF THE TRANSLATED PROGRAM"): save again.
  The practice areas' starts are made again by themselves the first time each one is chosen. High scores and the
  settings are kept.

## v0.1.1 (2026-11-20)

- **A CRT look:** PICTURE AND SOUND > CRT. SCANLINES draws the picture as a tube's beam does, its lines wider where
  the picture is bright; ARCADE and PVM add a phosphor mask (a slot mask, an aperture grille). Best full screen or
  in a large window.

## v0.1.0 (2026-11-20)

The first release.

- **The arcade game, translated:** Makaimura (Japan revision G, MAME's `makaimurg`), its 6809 program and its Z80 sound
  program translated into C, on a model of the board: the same as MAME 0.289 at every frame checked (both loops,
  every stage, the ending, the test mode), picture for picture and sample for sample.
- **Two accuracy modes:** "MAME 1:1", or "BOARD": what the real board also does (the sprite copy halting the CPU,
  the palette's flashes in busy scenes).
- **The ROM set's window:** on the first run, drop `makaimurg.zip` and `gng.zip` onto it; they are kept in `rom\`.
- **Save states** (F5, F7, F6 the slot; 8 slots), **practice** (any area of the first loop), **replays** (each game
  kept if you want it at its game over, played again from the menu) and **high scores** kept between sessions.
- **Side panels** on a wide window: the player, the stage, the rank, the controls, the slowdown, the menu's help.
- **The menu:** the board's DIP switches, the picture (4:3 or square pixels, scaling, sharp or smooth), full screen,
  the volume, every control (keyboard and two gamepads), reset.
- **Recordings:** F12 records the board's picture and sound into an AVI.
- **Updates:** the newest release looked up as the game starts and offered on the menu (UPDATE TO V...): downloaded,
  checked and installed only if you choose it, your files kept. The version is in the window's title and on the menu.

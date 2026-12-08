# Makaimura Recomp: the plan

Roughly in order; each milestone is checked against the reference before it is ticked. `[x]` done, `[~]` started.

## M0. The repository

- [x] Repository, `AGENTS.md`, this plan, `docs/hardware.md`, `.gitignore` (nothing from the ROM)
- [x] arcade-decomp as `tools/core` (CapsLock4284/arcade-decomp, `timing-model`, as DonPachi Recomp's)
- [x] The ROM set: `tools/makaimura_rom.py` (MAME's makaimurg and its parent gng: CRC32, SHA-1, regions, banks)
- [x] The parent set `gng.zip` (sound program, graphics, PROMs): all 19 files with MAME's SHA-1; MAME 0.289 says
      "romset makaimurg [gng] is good"
- [x] Licence: BSD-3-Clause (`LICENSE`), as the sibling projects

## Accuracy: MAME mode, then board mode (`docs/accuracy.md`)

- [x] Decided: match MAME exactly first; then the real board's behaviour 1:1 (jotego's jt_gng research), as a
      switchable mode (`gng.accuracy`, `gref --accuracy`), board mode the final default; both stay playable,
      the player choosing one in the game (`[game] accuracy` and the menu, once board mode differs)
- [x] Board mode: the sprite DMA's halt of the 6809 (docs/accuracy.md #1, after jt_gng's jtgng_objdma.v): an
      access to 3C00 (read or write) halts it 194 cycles in the blank (else until the blank), 96 sprites drawn;
      gref and the translation the same in board mode (`tools/check_translation.py --accuracy board`), MAME mode
      unchanged (the translation against gref, gref against MAME); playable: `accuracy = board` in
      makaimura.ini and the menu
- [ ] Board mode #1, to settle: the DMA's latency to a cycle, the 6809's self-refresh during it, the IRQ
      flip-flop at the reset's SYNC loop (a recording of the board's boot and of a slowdown)
- [x] Input scripts that reach busy scenes (`tests/controls/make_stages.py`: stage2, stage4; the stage <$72 and the
      lives <$60 written: a test's cheat, "FRAME mADDR VALUE" in gref, gng_headless and makaimura --inputs): in
      board mode the game slows down where MAME mode does not (stage 2: 4 frames, stage 4: 3, in 12000)
- [x] Board mode: the palette's bus conflicts during the active display (the "lightning" glitch), after jt_gng's
      jtgng_colmix.v; the picture drawn as the beam goes (docs/accuracy.md #2, #2b); gref and the translation the
      same in board mode, MAME mode unchanged (against gref and against MAME)
- [x] Board mode #2 seen in busy scenes (`gng_headless --palette-conflicts`): the palette routine runs into the active
      display in stages 1, 2, 4, 5; in stage 4 the cave's background flashes yellow for 1-3 frames (board mode only),
      the "yellow flashes" of jt_gng's option
- [x] Board mode #2 against a recording of the board (docs/accuracy.md #2): the same in kind, as a recording allows
      (the game's state is not a script's, so not pixel by pixel): the background's colours wrong in single frames
      while the slowdown lasts, the sprites untouched, never in MAME; in board mode tests/controls/bosses5.txt's
      dragon flashes so (frames 4959-5101, every other frame at first)
- [x] Board mode: a read of 3C00 starts the DMA (jt_gng's decode has no R/W)

## M1. The 6809 program, read

- [x] Disassembler (`tools/m6809/disassembler.py`): the three pages, every addressing mode, control flow
- [x] Disassembler checked against MAME's (`build/bin/oracle_m6809`, `tools/m6809/compare_with_mame.py`): the same
      at every address of 6000-FFFF and of each bank, and for every opcode with every postbyte
- [x] Static analysis (`tools/m6809/analysis.py`): from the vectors, bank tracking through the 3E00 latch, the
      jump tables found from `LDr #table` before `JMP/JSR [acc,r]` and `LDr acc,r / JSR ,r`, the 4 jumps through
      registers by their tables in symbols.txt (below): 16823 instructions, 79.7% of the fixed ROM; every
      instruction the reference ran in every script is found (the coverage, below)
- [x] The dispatch tables in `symbols.txt` (IRQ states, round robin jobs, the main loop's tasks, the objects'):
      the 21 tables the analysis reads, with their sizes where it read past their end
- [x] No illegal opcode reached, no flow out of the ROM: the tables the analysis read past their end have their
      sizes in symbols.txt (7EFF, 9AA8, B103, B196: data after them that looked like addresses), and a table in the
      window is read in its own bank (4:55E4 at DD71, 4:4942 at A0BE: read with no bank they gave FFFF); a size in
      symbols.txt wins over the analysis's guess
- [x] AA36 `JSR [B,U]`: U = AA41 (its 4 entries, AB83 among them: found as the stage scripts reached stage 4, the
      translation's safety net stopping at it); 6F76: the stage's table 6F90 (stage 6) added
- [x] The analysis' 4 jumps through registers (6F76, 9AF4, AA36 twice) have their tables in symbols.txt; every
      instruction the reference ran in every script is found statically (below)
- [x] Input scripts for the reference (`tests/controls/`): walk_right (a coin, start, walking, jumping, throwing),
      long_play (`make_long_play.py`: 40000 frames, four credits, a two-player game, pseudo-random moves, the
      service switch), stage1-6 and loop2_stage0, loop2_stage6 (`make_stages.py`: the stage, the loop <$7F, the
      weapon <$73 and the lives written: a test's cheat); every instruction they and the attract mode run is found
      statically (10830 addresses, `gref --executed`, `disassemble.py --executed`); then the ending (ending: Astaroth
      beaten in the second loop), every weapon (weapons) and every enemy (the scenes of the coverage, below)
- [x] The object dispatch at 9AF4: U from the table of tables at 9AFE by the object's type (0-5), JSR [A,U] by its
      state (0-3): its six tables in symbols.txt (long_play met the types walk_right had not)
- [x] The two-level table at 6F6B: by <$72, the stage (6F78: 7 tables' addresses, stages 0-5 6F8A, stage 6 6F90),
      then <$0B; each table runs to the next or to code
- [x] A safety net for the translation: an address the static analysis missed is reported (m6809_fault: the
      message box in the window, stderr in gng_headless), never run wrongly (it found AB83)
- [x] The RAM overlay: bank 3's 560C-5659 copied to 1A00 and run there (the boot's ROM check): symbols.txt's
      `overlay`, analysed and translated from the ROM bytes the boot copies, checked in RAM before it runs; its 31
      instructions run in every script
- [x] Every jump through a register resolved, checked against the reference's executed addresses (all scripts)
- [x] Coverage of the program ROM (`tools/coverage.py`: gref on the attract mode and every script): every address
      run is an instruction the analyses found (6809 and Z80); 99.9% of the 16823 instructions found are run by
      the scripts (the Z80's: 98.8%, 1163 of 1177); the fixed ROM is 79.6% code run, 9 bytes of code never run, 19% data, banks 0-2 and 4
      data only (graphics' tables, the stages' maps), bank 3 code (the boot, the test mode, the ranking) and data
- [x] The code never run: 249 routines (6.7 KB) down to none (`make_stages.py`: bosses5, red_arremer0,
      satan4_beaten, magician0, stage0_end, no_cross5, illusion6, astaroth6, window_giant1, pillar2,
      magician_beaten0, crows1, flying_knights0, big_men1, window_giants5, dragon5, satan4_flight,
      flying_knights_hit0, magician_spell0, fliers0, armour0, astaroth_first6; `make_features.py`: ranking,
      service_pages): Big Man, the dragon, Red Arremer and Satan fought and beaten, the magician (type 7) and its
      spell, a stage's end through the key, the gate and the map, the weapon's and the illusion's messages, the
      ranking's initials in its three places (play_name_entry), the test mode's hidden pages (coin 1 held as it
      starts), Astaroth beaten in both loops, the window giants, a pillar, the perched crows, the flying knights,
      the armour taken back, the object type 0's fliers. Placed scenes write the camera's record (0630) and the
      map's place (<$91) as well, so that the map's events come where they belong. What the game never does is run
      by RAM writes (`*_forced*`): the crows of variants 0-1 (crows_forced1: no list holds them), Red Arremer's
      wait (arremer_forced1: only from a window flier of variant 0, which no list holds), a window flier of variant
      2 (flier2_forced1), a bridge flame's death (flame_forced3: nothing can kill one).
- [x] The routines partly run: 93 (897 bytes) down to 9 (27 bytes). The branches taken by scenes
      (`make_stages.py`: transformed0, dragon3, satans5, satan4_crouch, window_giants4, big_man_end0,
      big_man_play0, big_man_edges5, big_men_left1, midway_hurry0, stage_map4, rank_top0, difficulty_top0, run1,
      fliers_play1, zombie_ledge2, skeleton_leap4, big_man_wake0, pillar_wait2, petite_devils1, red_arremer_dodge0,
      red_arremer_fly0, satan_wait5, big_man_left5, and random unhurt play: play0-6; `make_features.py`:
      service_dips, coinage, ranking's name entry by a fixed path). Placed scenes need the camera's record written
      (camera_at) for their objects to come on screen.
- [x] What the game never does, forced by RAM writes (`*_forced*`, `forced0`): stage_end_forced0 (stage 6 cleared
      with the cross), transformed_forced0 (a life started transformed), ending_walk_forced6 (the ending's walk from
      left of the room), ending_demon_forced6 (ending_demon_2's state), zombie4_forced0 (a wave's 4th zombie),
      flier0_wait_forced1 (a variant 0 flier's wait), forced0 (an odd map row at a scroll's start, a text row's
      bit 7), satan_forced0 (a Satan in stage 0, the camera low), satan_high_forced4 (Satan above the camera),
      red_arremer_aim_forced0 (Red Arremer aiming from below Arthur), petite_devils_forced1 (under the floor, past
      11ED), dragon_turn_forced5 (stage 5's dragon turning down), big_man_jump_forced5 (Big Man's jump kinds at
      its arena's end), big_man_forced0 (a big man of variant 3, removed far from the camera). The boot's RAM and
      ROM tests' failures on a faulty board (`make_features.py`: faulty_sprite_ram, faulty_text_ram, bad_rom,
      bad_bank: the script's "0 faulty ADDR" and "0 rOFFSET VALUE", gref and gng_headless only). The 6809: 99.9%
      (16806 of 16823 instructions run).
- [x] The 9 left (27 bytes) are not forceable (`symbols.txt`): task_11 and coin_count_x (a jump table's phantom
      entries: forced, they run on into the RAM) with task_0F_b's bytes behind task_11's entry; the object pools
      found full (object_new, prop_new: only the stage's set-up asks without testing the count, in the frame that
      starts the pools); the negative sines of crow_wave and window_flier_turn (bank 4's table, ROM, has none);
      the stage after 6 (stage_key_next: with stage 6 written, 711F leaves for 71C3 before the objects run);
      enemy_killed_1's EB71 (<$E1 cleared and made of the weapons' 5 bits in the same call). Their translation is
      checked instruction by instruction against MAME's core (`compare_lift_with_mame.py`: the 3983 forms of
      every instruction found, 50 states each), not in context
- [x] The sound program (Z80): the commands 11, 13 and 39, which the 6809 never sends, put in its sound queue
      (sounds_forced0: their entries 09B2, 09C6, 381C in the table at 011F). The 14 instructions left are the
      sound data's: sequence opcodes no sound uses (05A3's entry 1, 05C3; 0759's entry 3, 07AB; 07D6's entry 0,
      0746), a note length of 0 (054D) and RST 20's index crossing a page (0024). All 64 commands sent in turn reach
      none of them; the data is ROM: not forceable

## M2. The reference (`tools/reference`, "gref")

- [x] MAME's MC6809 core built standalone (`tools/reference/stub/emu.h`; m6809make.py at build time): `gref`
      boots the program to its title (1200 frames in 0.7 s)
- [x] The sound board (`tools/reference/sound/gsound.cpp`, `gref --sound`): MAME 0.289's Z80 and ymfm's YM2203
      (tools/reference/mame: MAME 0.289's own copies; arcade-decomp's are older) on the sound map of gng.cpp, the
      Z80 run lazily up to each event as MAME's scheduler does (the latch's and the LS259's writes at the 6809's
      time, its 240 Hz IRQ restarted as its reset is released, the frame's end), each YM2203 at ymfm's medium
      fidelity (MAME's: 125 kHz), MAME's routes (SSG 0.40, FM 0.20); a WAV of the mix
- [x] Checked against MAME (`tools/mame_trace.py --sound`): walk_right's 214 latch writes, 1,201,454 YM2203 writes
      (Z80 cycle, chip, port, value) and the Z80's RAM at 6673 of them, every one the same. Two MAME effects
      found and documented (docs/accuracy.md #6, #7): its time origin (2110 6809 cycles) and its Z80's start a
      cycle after its reset is released
- [x] The board model (runtime/) driven by them: frame timing (384x262 at 6 MHz), VBLANK IRQ, sprite DMA
      (and its halt of the CPU), the sound latch, the Z80's 4 IRQs a frame (gref and gng_headless on gng/board.h)
- [x] Per frame: state hash (`--hashes`), executed addresses with their bank (`--executed`), every transfer
      of control (`--jumps`), registers at an address (`--registers-at`), input scripts (`--inputs`), the picture's
      hash (`--picture-hashes`), the sound board's (`--sound`)
- [x] Ground truth from MAME itself (`tools/mame_trace.py`, `tools/mame/trace.lua`, MAME 0.289): the bus
      0000-2FFF and the PC at every VBLANK identical to gref's, 1200 frames of the attract mode and 7000 frames
      with a game played (`tests/controls/walk_right.txt`)
- [x] The picture (`--pictures N`): every frame of walk_right (7000) the same as MAME's screen, pixel for
      pixel, upright and flipped (`--dsw1 5F`). MAME's `screen:pixels()` at a frame notifier is the previous
      VBLANK's indexes in this VBLANK's colours: the check samples gref the same way (`--pictures`); `--ppm` is
      the board's own picture
- [x] Frame 0 (the first VBLANK after power-on) differed from MAME's: the screen is flipped from power-on (the
      LS259 starts at 0 and Q0 drives the flip through an inverter) until the boot writes 3D00
- [x] DIP switches from power-on in both runs (`--dsw1`, `--dsw2`; trace.lua's MK_DSW1/2). MAME keeps a game's
      DIP switches in its cfg directory across runs, `-noreadconfig` or not: each MAME run starts from an empty one
- [x] The window's sound against MAME's WAV (`tools/compare_mame_sound.py`: MAME's -wavwrite at 48 kHz, the mix
      through the window's resampler): the YM2203s' sample grid MAME's in MAME mode (docs/accuracy.md #6b, found
      so: correlation 0.92 to 0.972); the level within 0.01 dB, every third-octave band within 0.2 dB up to 10 kHz;
      what is left the resamplers' (MAME's filters more above 12 kHz)

## M3. The board model (`runtime/`)

- [x] Bus: RAM, sprite RAM, the two layers' RAM, inputs and DIP switches, palette, latch, scroll, DMA, LS259, bank
      (`runtime/src/board.c`: the same bus as MAME's at every VBLANK, `tools/mame_trace.py`)
- [x] Video (`runtime/src/video.c`), checked against MAME's screen: text layer (2 bpp, pen 3 transparent), background (3 bpp, 16x16, column-major, scroll, split
      priority: group 0 all behind, group 1 pens 0 and 6 behind), sprites (4 bpp, buffered, pen 15 transparent,
      drawn from the last to the first), flip screen; 256x224 out of the 256x256 drawn
- [x] Palette RGBx 444 (3800 RG, 3900 B), its power-on contents as MAME's machine_reset
- [x] Flip screen (the LS259's Q0 inverted; DSW1 bit 7, and the second player's turn in a cocktail cabinet):
      the picture turned 180 degrees in its 256x256, as MAME 0.289's tilemaps and sprites flip
- [x] Sound: the Z80's bus, the latch, two YM2203 (ymfm), the mix (MAME's routes: SSG 0.40, FM 0.20), YM reset via
      LS259 bit 1 (`runtime/src/sound.c`, `ym2203.c`: M5)
- [x] Timing: cycle-exact 6809 (the CPU's cycles as MAME's core counts them), the DMA's stolen cycles, the
      palette's bus conflicts (board mode: docs/accuracy.md #1, #2)

## M4. The translation (6809 to C)

- [x] `tools/m6809/lift.py`: every instruction into the core's IR (v60/ir.py) as MAME's microcode does it: its bus
      cycles in order, each at its cycle (the opcode space's: operands, dummy reads, VMA reads of FFFF), every
      flag as set_flags sets it; the IRQ's entry (IrqEntry). Its cycles are the instruction's time
- [x] Checked against MAME's core (`build/bin/oracle_m6809_step`, `tools/m6809/compare_lift_with_mame.py`, the IR
      run by `tools/m6809/interpreter.py`): registers, flags, cycles and every bus cycle (kind, address, value,
      cycle) the same, the program's 3983 instructions from 50 states each, and every opcode of the three pages
      with every indexed postbyte (200632 cases)
- [x] The IRQ's timing (MAME's core): an instruction always runs to its end, and interrupts are looked at in MAIN
      only, before the next one, so the IRQ held from the VBLANK is taken at the first instruction boundary at or
      after it (the arcade's slowdown: the frame's work interrupted where its cycles say)
- [x] The translation scaffold (`tools/m6809/translate.py` -> build/generated/program, never committed): every
      instruction the C of its IR, the board's time set before each data access to the end of its bus cycle;
      regions entered at any instruction, a trampoline (`runtime/src/m6809.c`) that dispatches the address a
      region leaves for (the bank's in the window), so the 6809's stack is the only one; the IRQ taken at the
      first instruction boundary at or after the VBLANK, its handler run nested until its RTI comes back;
      SYNC and CWAI in the runtime; an address the analysis did not find is a fault (logged), never run
- [x] Banked code keyed by (bank, address), dispatched with the latch's bank; the RAM overlay at 1A00 translated
      from the ROM bytes the boot copies (symbols.txt's `overlay`), checked in RAM before it runs
- [x] `build/bin/gng_headless` (`ports/headless/main.c`): the translated program on the board model, gref's
      outputs; `tools/check_translation.py`: against gref, the bus at every IRQ taken (with its PC and cycle), at
      every VBLANK, and every picture (`--picture-hashes`): the attract mode (1200 frames, 890 IRQs), walk_right
      (7596 frames, 7286 IRQs) and long_play (39700 frames, 39390 IRQs) the same; `tools/mame_trace.py --against gng_headless`: against MAME itself, walk_right's 7001
      frames and 7000 pictures the same. 7001 frames run in 3.9 s with a picture each
- [x] The IRQ taken as a jump to its handler (M6809_CHECK leaves the region; RTI goes where the stack says): the
      program switches tasks in its IRQ (the round robin's 6619: STS, another stack), so a handler need not come
      back where it was taken; the nested handler the runtime had faulted ("nested too deep") in stage 2 in board
      mode, where gref (MAME's core) played on
- [x] Every stage, both loops, frame by frame against the reference, in both modes (stage1-6, loop2_stage0,
      loop2_stage6: bus, IRQs, pictures, sound the same as gref's)
- [x] The ending against the reference in both modes (`tests/controls/ending.txt`: loop2_stage6's, its stage
      cleared at frame 2100 as E799 clears one, <$08 = 2: 7D3F, 7E18 sets <$7F = 2, 71D7 plays it, 724F back to the
      first loop): bus, IRQs, sound, pictures the same as gref's ("CONGRATULATION", "RETURN TO STARTING POINT")
- [x] The features no script had reached (`tests/controls/make_features.py`): the test mode (service_mode), every
      weapon (weapons), a cocktail cabinet flipped with 7 lives, two players and a continue (cocktail), free play
      and the other DIPs (dips), each stage cleared in turn (clears); against the reference in both modes

## M5. The sound program (Z80)

- [x] The sound program's lift (`tools/z80cpu/lift.py`) after MAME 0.289's z80.lst: every access at its machine
      cycle's start, the flags the program can see (S Z H P/V N C; it never stores F, has no DAA, no LD A,R: the
      translator refuses them); checked against MAME's core (`build/bin/oracle_z80_step`,
      `tools/z80cpu/compare_lift_with_mame.py`): every instruction of the program and the IRQ's entry, 47040 cases
- [x] Its static analysis (`tools/z80cpu/analysis.py`): RST $30 is a jump through the words after it, a return
      address pushed by hand is code; every address the reference's Z80 ran is found (1177 instructions)
- [x] Translated (`tools/z80cpu/translate.py` -> build/generated/sound) on the runtime's Z80 (`runtime/src/z80.c`:
      a trampoline run up to a time, the IRQ a jump to 0038, EI's delay, HALT) and the board's sound side
      (`runtime/src/sound.c`: the latch by time, the 240 Hz IRQ, Q1's reset, MAME's start a cycle late):
      walk_right's 1,201,454 YM2203 writes the same as the reference's (so as MAME's) to the cycle, and the Z80's
      RAM at each of them (`tools/check_translation.py`)
- [x] The game's own YM2203 (`runtime/src/ym2203.c`, after ymfm) sample for sample the same as ymfm's
      (`build/bin/ymcheck`, the reference's write logs: walk_right's 14.7 million samples a chip, long_play's 83.2
      million, every output); the program selects prescale 3 (addresses 2D then 2E): the FM every 3 samples, the
      SSG resampled 2:3; on the game's sound board (`runtime/src/sound.c`): its mix the same as the reference's
      WAV byte for byte (`tools/check_translation.py`). The plan it followed:
      - `runtime/src/ym2203.c` after ymfm (credited): what ym2203 uses of it, at MAME's settings: medium fidelity,
        prescale 6 (the FM clocked every 6 output samples, its output through the DAC's 10.3 float round trip),
        the SSG resampled 4:3 (ssg_resampler); the FM engine for OPN (opn_registers: 3 channels, no LFO), its
        operators (phase, envelope with its rates and the SSG-EG, the attenuation tables), the timers (A for CSM)
      - `tools/reference/sound/ymcheck.cpp`: a write log (gref --ym-writes) fed to ymfm's ym2203 and to the C one at
        the same samples (sample n from Z80 time 24 n, a write before the samples that start after it), every
        output (FM, SSG A, B, C) compared; then the game's mix (MAME's routes) and its samples by frame
      - the headless runner and the check: the samples' hashes against gref's (`--wav` already writes the mix)
- [x] The game's sound against the reference's: the YM2203 writes to the cycle, the samples, the mix
- [x] The mix out to the host: resampled from 125 kHz to the device's rate (`ports/sdl2/resampler.c`, against
      scipy's: `tools/check_resampler.py`)

## M6. Readable C

- [x] The core's decompiler on the 6809's IR (structured C, no CPU left), checked frame by frame again
      (`docs/decompilation.md`; branch `m6-readable-c`), the game since it matched gref everywhere:
      - [x] Functions: the program split into functions (the vectors, the calls' targets, the tables', symbols.txt's)
            and each lifted into the decompiler's blocks (`tools/m6809/function.py`: calls and returns as C has them,
            the jumps through tables as switches, the banked window's code by its bank, PSHS/PULS as the stack's
            slots); `tools/m6809/decompile.py --check`: 1208 functions, 17398 instructions, no stack pointer left.
            symbols.txt: the tables the analysis cannot link to their jumps (`jump=`), table 4:5C20's size (its 21st
            word, E864, was data taken for code), the boot's RAM test returning through Y (`return=Y`)
      - [x] The board's time kept as the translation keeps it: each instruction's cycles after it (the IRQ taken
            there, a call of its handler: it always returns where it was taken, checked over every script in both
            modes; the "nesting" was the next IRQ due at the RTI, in slowdown), the accesses that may reach
            1E00-3FFF (sprite RAM, video RAMs, palette, devices) at their bus cycle; ANDCC/ORCC/PULS CC as the
            runtime's mask; where the IRQ cannot come in (the functions only the masked code runs: 16367 of the
            17398 instructions), a block's cycles at once
      - [x] The C written by the core's passes (data flow, signatures, structure, variables, the writer) into `src/`
            (ignored, from the ROM): 1208 functions, no goto; built as `gng_headless_c` on
            `runtime/src/m6809_program.c`
      - [x] Checked frame by frame against gref, every script in both modes (`tools/check_translation.py
            --decompiled`): the bus at each IRQ but the stack (02C0-02FF, the deepest S goes, and <$E2-<$E3), each
            IRQ's cycle, the pictures, the YM2203 writes and the sound: the 17 runs of each mode the same as gref's.
            Found on the way: the program's data read through a pointer may be the window's in its bank (ROM8
            through the board)
      - [x] D (A:B) a variable of its own (the Z80's pairs; a function that loops back to its start gets an entry
            block of its own, or what the pairs put at its start would run each time round), the flags of a
            subtraction or an addition in the core's forms: 1084 branches compare values (628 before)
      - [x] Save states on the readable C: taken where the main loop waits for work (617F, symbols.txt's idle: the
            C's stack is the main loop alone), U kept; the run from a state the same as the uninterrupted one
            (`tools/check_states.py --program build/bin/gng_headless_c.exe`)
      - [x] The work RAM's 16-bit values as read16/write16 (684 of them), the dispatches through a table the code
            loads right before as switches on the offset into it
      - [x] The game is the readable C: `makaimura` on gng_decompiled, `makaimura_translated` kept to compare; the
            window's pictures the same as the translation's (walk_right, frames 2000-7000), its states saved and
            loaded the same, the translation's refused ("A STATE OF THE TRANSLATED PROGRAM"; the practice's starts
            made again); `tools/make_release.ps1` refuses an .exe that is not the readable C
      - [x] The stack's bytes in the work RAM as the 6809's (m6809_stack_byte, m6809_stack_moved: S in cpu.s): in
            stage 3 from its midway point (tests/controls/midway3.txt) the program draws a block of the map whose base
            (4200's table, bank 2) is 0000, 633F reading its tiles at 02F8-02FF, the 6809's stack (the return
            addresses 617F, 62FA and the registers pushed): the background's 284C-284D, 286C-286D, 2C4C-2C4D, 2C6C-2C6D
            at frame 1922. The only read of the stack as data in every script (gref: the reads of 02C0-02FF but PULS,
            RTS, RTI and the code's own slots). Above the IRQ's frame the stack is now the same as gref's; the IRQ's
            frame (the registers it pushes) and <$E2-<$E3 are still left out of the checks
      - [x] The switches through a table by an accumulator zero-extended: satan's BDE2 (ASLB / JMP [B,U]) took the
            whole of D, the core's writer printed `d * 2u` (its Switch value from `expr`): no case with A set, Satan's
            state 1 ran nothing (tests/controls/satan4.txt). To report to arcade-decomp
      - [x] Each function alone against MAME's core (`tools/m6809/check_functions.py`, `fcheck`: docs/decompilation.md):
            from the states the 21 scripts call each one in (real), those changed with values the game gives
            (plausible), and made up (wild; unowned: the 255 functions no script calls, from the others' states),
            what every caller agrees a register holds kept (`src/functions.txt`). Real 70078 runs and plausible
            1107091 the same as MAME's; of 2.14 million made up, 4 differ, each a made-up pointer writing onto the
            6809's live stack (the C keeps what it pushes in variables). The runs where the original reads past a
            table (symbols.txt's `jump=` tables too) or runs code the analysis never found are left out
      - [x] fcheck in board mode (`--accuracy board`): the runs from the state's board time, every time the board
            asks for it compared (the beam). Real 70281 runs and plausible 1110268 the same as MAME's; of 2.14 million
            made up 2 differ, made-up pointers onto the stack again. Left out too: reads of <$E2-<$E3 holding the round
            robin's S (the C keeps it in a variable) and, board mode, of 3C00 (it starts the DMA)
      - [x] The readable C the game again (`tools/make_release.ps1 -Program readable`, the default): v0.3.0, every
            function named and checked alone. v0.2.3's states (the translation's, taken at any instruction) are
            refused: the readable C goes on only from the main loop's idle (617F, S 0300); the owner chose to break
            them rather than run the translation up to the idle
      - [x] The conditions still on flags (`(carry == 0u) == 0u`), the per-instruction m6809_block of the code the IRQ
            may interrupt (the main loop's tasks: 745 of them) written shorter: 1360 branches on values (from 438 on
            flags to 157: those a call hands back, the work RAM's where the IRQ may come in between), each
            m6809_block on its instruction's line and each m6809_at on its access's (the C 48772 lines to 36958).
            fcheck, both modes: real and plausible all the same; of 3.15 million made up, 6 differ (MAME mode) and 4
            (board), each a made-up pointer onto the live stack or the routine's own scratch bytes (<$E0-<$EF)
- [x] Names: routines and RAM in `symbols.txt` as the game is understood (player, enemies, stages, score...): the
      IRQ's jobs, the game states and steps (by the scripts that reach them and the messages they draw), the
      controls, the DIPs, the task and sound queues, the random numbers, the animations, the texts' screens; the
      var lines reach the C (type=, count=); the continue; the objects as a structure (`struct object`: 0x40
      bytes, X 0x10 into each: `object+10`), their 16-bit fields as read16/write16. The player's record (PLAYER, 0500), the objects at 0880 (objects_handlers, 40 of
      0x30 bytes), the shared routines' X (param lines: 4473 accesses as fields), the 18 types' handlers by number
      (object_type_NN, where each runs); what the types are by the sprites they draw (gref --registers-at F79D: the
      object and its first sprite; y counts up, the screen's is 256 - (y - camera_y)): the crows and bats, the petite
      devils, Red Arremer, Big Man, the skeletons, the zombies, Astaroth, the man-eater plants, the caves' pillars, and from the stages' midway points (<$81 = 1: tests/controls/midway1, 3,
      4) the town's window fliers and window giant, the bridge's flames; the 4 records at 0530 are Arthur's shots,
      their type the weapon (<$73: the torch, the lance, the axe, the cross, the dagger). The dragon (type 12: stage 5, up the tower:
      Arthur and the camera moved there by RAM writes, alive: tower5), Satan (type 6: stage 4's last climb, Arthur
      held there while the camera comes: satan4). Every function named (no sub_ left), every variable of the
      work RAM (no unk_ left: the scroll's points in the background RAM, the camera's limits, the bonus lives, the
      coin slots as a structure...), each type's own fields (scoped lines; on the records at fixed addresses too:
      `instance ... FAMILY`); 10 accesses left as unk_ fields, bytes several types share (enemy_killed's 1E-1F,
      record_appear's 1E) or one routine only clears. (The core's BELOW path
      fails: pointers.py's access function has a local 'moved' that hides the module's moved(); STRUCT+OFFSET
      instead)

## M7. The game in a window (`ports/sdl2`)

- [x] A first window (`ports/sdl2/main.c`, `build/bin/makaimura`): the picture scaled, keyboard (MAME's keys, and Z/X)
      and a gamepad, the 4-way joystick, the sound (the board's 125 kHz mix averaged down to the device's rate),
      the board's own pace (59.637 Hz), F3 reset, a message where the program faults
- [x] The ROM set read from its zips or folders by the game itself (`runtime/src/rom_set.c`, `runtime/src/inflate.c`:
      zip and DEFLATE from their specifications, a file known by its CRC-32 and size): its regions the same as
      `tools/makaimura_rom.py`'s byte for byte (`gng_headless --rom PLACE --write-regions FILE`), from the two zips,
      a folder, stored, fixed-code, dynamic-code, Huffman-only and RLE zips, a merged set; a damaged zip refused
- [x] Settings (`ports/sdl2/settings.c`: makaimura.ini beside the program, written with what each does): the
      window, the picture, the sound, the ROM's place, every key and button
- [x] The picture as the arcade's 4:3 monitor shows it (or square pixels): fit, integer or stretch, sharp pixels
      (enlarged by whole numbers, then smoothed by the rest) or smooth; full screen (F11, Alt+Enter); vsync; the pace
      the board's 59.637 Hz by the clock, or a frame a refresh of the display (`sync = display`, 0.6% fast at 60
      Hz: not tried on a display yet); nothing drawn while the window is hidden or minimized (a hidden window's
      vsync is throttled by Windows: the board slowed with it). At 1:1 the window's picture is the board's, pixel
      for pixel (`makaimura --shot`, `gng_headless --ppm`)
- [x] The sound resampled with a windowed sinc (`ports/sdl2/resampler.c`: Kaiser, 128 taps, cut at 20 kHz):
      69.7 dB from scipy's resample_poly below 18 kHz on walk_right's sound, at 48 and 44.1 kHz
      (`tools/check_resampler.py`, `build/bin/resample_check`); the queue primed to its latency and kept there by
      nudges of the rate (at most 0.5%): on the device (WASAPI), 21-59 ms queued for a 50 ms latency over 2400
      frames, never empty
- [x] DIP switches as game options, by MAME's names (mame makaimurg -listxml): lives, difficulty, bonus life,
      coinage, coinage affects, demo sounds, flip screen, cabinet, service mode (makaimurg has no invulnerability
      DIP: DSW2's eighth switch is unused); lives = 7 checked on the picture
- [x] A menu in the window (`ports/sdl2/menu.c`; Esc, F1, the pad's right stick): the game's options, the
      accuracy mode (MAME 1:1 only until board mode differs), the picture's shape, scaling, pixels, full screen, the
      volume, reset, quit; written with the game's own font (its text layer's characters are ASCII), kept in
      makaimura.ini as it closes
- [x] The menu's accuracy choice: "MAME 1:1" or "board" (both playable; from the board's start, F3)
- [x] Recordings (`ports/sdl2/recorder.c`; F12, `makaimura --record FILE`): the board's frames and its sound into
      an uncompressed AVI (OpenDML: no 1 GB limit; the 4:3 in its vprp), in the board's time: its pictures the same
      as `gng_headless --ppm`'s at the same frames, its sound the same sample for sample as gng_headless --wav's
      through the resampler at 48 kHz (`resample_check`); `--record-inputs FILE` writes the controls as an input
      script (the DIPs too) that `--inputs` plays again: the same AVI byte for byte; `--accuracy` for the mode;
      `tools/side_by_side.py` puts two recordings side by side (ffmpeg)
- [x] Videos to share (`ports/sdl2/view.c`, `encoder.c`; PICTURE AND SOUND > RECORDING, the default): the window's
      view drawn by the CPU (the picture sharp, smooth or the CRT's, the panels: 2560 x 1440, 1920 x 1080) into an
      MP4, H.264 and AAC, on a thread of its own a few frames behind; Media Foundation on Windows, ffmpeg elsewhere
      (`MAKAIMURA_FFMPEG`). Checked: the board AVI the same byte for byte as before; the video's frames as many as
      the AVI's, its sound the AVI's (correlation 0.9999, no lag), the picture right side up and in BT.709
      (33 dB on a test pattern), the CRT's window shot unchanged; 1500 frames recorded at the board's pace (both
      encoders; about 115 frames a second drawn and encoded sharp, 88 with the CRT, here)
- [x] The keys and buttons changed from the menu (CONTROLS: Enter, then the key, the pad's button or trigger; a key
      taken from whatever had it; Delete: its defaults; Esc: as it was), kept in makaimura.ini; checked with
      `makaimura --menu N --menu-keys LIST --shot N FILE` (the keys pressed on the menu, the settings saved)
- [x] The second player's own controls (3002), as the board's: the program reads them for a cocktail cabinet's
      second player (691C) and for either player's buttons at the continue (76D8); MAME's keys (R F D G, A, S) and
      the second gamepad; in the menu's CONTROLS page (which scrolls)
- [x] Side panels beside the picture on a wide window (`ports/sdl2/hud.c`): the player from the game's RAM (score,
      next life, lives, weapon, area, loop, rank), both players' controls lit, the board (mode, FPS, the frames lost
      to slowdown), the state slot, the window's keys, the menu's help; `panels_debug` adds the checks' sections
      (board mode's palette flashes)
- [x] Save states (`runtime/src/state.c`, `gng/state.h`): the whole board at a 6809 instruction boundary (the CPU,
      the memories and latches, board mode's raster, the Z80, the latch's history, the YM2203s), loaded from any
      VBLANK; F5 / F7, F6 the slot (8), SAVE STATE and LOAD STATE on the menu, files in `states/` beside the settings
      (one per accuracy mode: a state from the other mode, another ROM set or another build is refused);
      `tools/check_states.py`: from a state, every bus hash, IRQ, sound board hash, YM2203 write, sample and picture
      the same as the uninterrupted run's (both modes; walk_right, long_play, stage4, loop2_stage6; states at frames
      333, 1777, 3501); the window's `--save-state` / `--load-state` (and LOAD STATE from the menu at a VBLANK) give
      the same pictures
- [x] Practice (the menu's PRACTICE page): a game from the start of any area of the first loop (1-6); reached the
      first time from the power on, unpaced and silent, as tests/controls/make_stages.py does (a coin, start, the
      area written into <$72 right after it), saved where <$71 first says playing; kept in `states/` (by mode and
      DIP switches) and loaded from then on (the same game as reached: checked on the pictures)
- [x] Practice set up: the area (1-7, the last room too), the loop (<$7F), the weapon (<$73), the lives (<$60);
      the area's start kept one frame before it is played (<$71 0, <$0E 2: the next frame draws the weapon and the
      lives from those bytes), the choices written into that state's RAM (gng_state_ram) and loaded from it (the
      replay's start). Prepared unseen (a dark picture with how far it is), no longer the boot and the opening
      shown at full speed. The loop written there or with the stage, the same game (states at frame 2500, stages 0
      and 5); the weapon and the lives written at frames 1916-1919 drawn the same (gng_headless_c's pictures)
- [x] Replays (`ports/sdl2/replays.c`, the menu's REPLAYS): a game at a time, from the coin that began it (the
      board's state at the instruction boundary after it; a start's in free play; a slot's or a practice's state if
      it was played from one: "+") to its game over (<$28 cleared), as that state and an input script from it in
      `replays/`; at the game over the menu asks KEEP REPLAY or LET IT GO (a reset, a state loaded or quitting
      before it lets it go); played from the menu in its mode, the player's game from its end (`# end FRAME`);
      Delete, then Enter, deletes one from the list; `keep_replays` in makaimura.ini; a game and its replay give the
      same picture (`makaimura --keep-replays`: kept without asking, with --inputs too)
- [x] Speedrun timer (`ports/sdl2/speedrun.c`, the menu's SPEEDRUN, `speedrun_timer` and `speedrun_end` in
      makaimura.ini; asked for on Reddit): the board's frames (384 x 262 at 6 MHz each) from the VBLANK a START with
      no game on (<$28) is read from, the game on within 30 frames of it (a START in the game changes nothing), to
      the hit that beats Astaroth (his record, <$A5 - 0x10: type 0D, state 2) in the loop chosen (<$7F 0 or 1), or
      to the game over; a reset or a state loaded ends it; the left panel's TIMER section (CLEAR, OVER). Checked
      hidden: astaroth6 (2nd loop) and astaroth_first6 (1st) stop at frame 3611, 2211 frames (0:37.07), the other
      loop's and never's run on; walk_right's game over 4545 frames, the same with a START in the game or one
      without credits before; none from a loaded state (the transitions on stdout: "speedrun: ...")
- [x] Achievements (after DonPachi Recomp's; the owner's list): 24, read from the work RAM at each VBLANK
  - [x] Their detection and file (`ports/sdl2/achievements.c`, makaimura.achievements beside the settings: `id =
        YYYY-MM-DD`): areas 1-6 (stage_phase 2 by <$72; area 6 with the cross), the illusion and the true end
        (Astaroth's death by <$7F), the cross, "HAS NOT EFFECT" (area 6's end without it), one credit for the 1st
        loop and for both (no "CONTINUE PLAY ?", game_step 4), an area and the 1st loop without dying (<$60 down),
        an area without armour (<$AC), the frog (0503 = 4 in a stage played: the ending's Arthur has it too), areas
        1-5 with the lance only (only the cross ends area 6 and hurts Astaroth), the 5 weapons, a Red Arremer's
        death (type 5, state 2), the 1st loop at very difficult (<$41), an extra life (<$60 up in play), 100,000,
        500,000, 1,000,000 points; each player's own in a two players' game. Nothing earned by the attract mode's
        demo, a game a state was loaded into (a slot's, a practice's), a replay or an input script (`--inputs`:
        what it earns said on stdout, nothing kept). Checked: `tools/check_achievements.py` (gng_headless
        `--achievements`: 25 scenes, the attract mode, plain play, tests/controls' and make_stages' scenes, each
        earning exactly its list, the readable C and the translation alike); the file written and read back
  - [x] The notice over the right side panel's top (`hud.c`: 4 seconds each, one after the other; the picture's
        notice where the window shows no panels) and a jingle (`audio_out.c`: the port's own arpeggio, mixed at the
        volume, not in the recordings); the menu's ACHIEVEMENTS page (each one grey until earned, its date; its goal
        in the right panel); a check's run (`--inputs`) neither reads nor writes the file. Checked hidden with
        `--shot` (the page; stage0_end's and astaroth6's notices) and `--menu-keys`; the player's README, CHANGELOG
- [x] High scores kept between sessions (`ports/sdl2/hiscore.c`, makaimura.hi): the ranking 1518-1571 and the top
      score <$D0 (symbols.txt) written back at the first VBLANK with the program's own in place (as MAME's hiscore
      plugin), kept a second after the program changes it (a name entered: checked with long_play's game over, its
      score raised), written back after a state is loaded; logged as RAM writes in a replay; not with --inputs
      (but with `--high-scores`); `keep_high_scores` in makaimura.ini
- [x] The ROM set's window (`ports/sdl2/rom_drop.c`: its own 7 x 7 letters, the game's dark colours): when the set
      is not found whole, drop makaimurg.zip and gng.zip onto it (together or one after the other: the files known
      by their CRC-32), what is missing said by zip (the clone's 5 files makaimurg.zip's, the rest gng.zip's); the
      dropped zips copied into the program's `rom` folder, a dropped folder named in makaimura.ini; checked hidden
      (`makaimura --drop LIST --drop-shot FILE`)
- [x] The player's package (`tools/make_release.ps1`, after DonPachi Recomp's): release\Makaimura-x.y.z-win64.zip
      with makaimura.exe (the C runtime built in), SDL2.dll, README.txt (`ports/sdl2/release`), CHANGES.txt and the
      licenses; an allow list, no ROM, settings or saves, no ROM file's start in the .exe; the version CMakeLists.txt's
      (the menu shows it), its section in CHANGELOG.md; the unpacked package checked in an empty folder (the ROM
      window, the game)
- [x] Updates (`ports/sdl2/updater.c`: DonPachi Recomp's shared updater, its DEFLATE the runtime's): the newest
      GitHub release looked up as the game starts (not in a check's run), UPDATE TO V... first on the menu, its page
      asking and showing the download; the package checked by its SHA-256, put in place (the files it replaces
      renamed .old, gone at the next start), the game started again; CHECK FOR UPDATES in GAME OPTIONS and
      makaimura.ini; the version in the window's title and on the menu. Checked end to end in a sandbox against a
      public repository's release (`makaimura --update-test REPO VERSION`)
- [x] A Linux build and package (`tools/make_release.ps1 -Linux`: Docker, `tools/linux`): Ubuntu 22.04's gcc,
      SDL2 2.30.9 built and carried beside the program ($ORIGIN), the same allow list and checks as Windows', the
      packed game run from an empty folder with no display or sound device, recording the attract mode through
      ffmpeg (601 frames at 2560 x 1440). The updater takes `-linux-x86_64.tar.gz`
- [x] The Linux package's updater checked end to end against v0.4.0's release (in Docker: `--update-test
      alexgbor/Makaimura-Recomp 0.3.9`, UPDATE on the menu): the .tar.gz downloaded, its SHA-256 checked, its files
      put in place (the old ones .old, the program's executable bit kept, the same bytes as the package's)
- [ ] The game played on a Linux desktop (X11 and Wayland, a gamepad)
- [x] CRT look (`ports/sdl2/crt.c`; PICTURE AND SOUND > CRT, `crt` in makaimura.ini): in linear light, each line a
      Gaussian beam that widens with its brightness, a narrow horizontal spot, drawn by the CPU's threads at the
      picture's size on the screen (1.5-3.4 ms a frame at 896-1440 lines here); SCANLINES (the beam alone: the
      owner's choice, first after OFF), ARCADE (a slot mask) and PVM (an aperture grille); recordings and shots keep
      the board's own picture

## Later, maybe

- [ ] The other sets: makaimurc, makaimurb, makaimur, gng (World), gngt (US)...

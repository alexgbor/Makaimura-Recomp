#!/usr/bin/env python3
"""The achievements (ports/sdl2/achievements.c) against scenes whose outcome is known.

gng_headless --achievements runs the window's achievements on the board's RAM at each VBLANK and says what each run
earns. Each scene below must earn exactly what it lists, nothing more: the attract mode and plain play nothing, a
stage's end its area, the cross, the magician's spell, a Red Arremer's death... Some are tests/controls' scripts, the
rest made here from tests/controls/make_stages.py's scenes (a test's cheats: the RAM written), into a temporary
folder (never committed: they are not the translation's checks).

    python tools/check_achievements.py [--program EXE] [--verbose]

--program: build/bin/gng_headless_c.exe (the readable C, the window's game) by default; gng_headless the translation.
"""
import argparse
import os
import subprocess
import sys
import tempfile

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
CONTROLS = os.path.join(ROOT, 'tests', 'controls')
EXE = '.exe' if os.name == 'nt' else ''
PROGRAM = os.path.join(ROOT, 'build', 'bin', f'gng_headless_c{EXE}')
REGIONS = os.path.join(ROOT, 'build', 'makaimurg.regions')
DSW2_DEFAULT = 0xFB          # runtime/include/gng/board.h
VERY_DIFFICULT = 0x60        # DSW2 bits 5-6 clear (active low): MAME's gng.cpp "Very Difficult"

sys.path.insert(0, CONTROLS)
from make_stages import cleared, scene  # noqa: E402

UNHURT = [(frame, 0xAD, 0x78) for frame in range(2050, 9000, 60)]    # (the blink after a hit: nothing touches him)


def stage_end(stage, weapon=None, ram=()):
    """the stage cleared where Arthur is (stage_phase 2 written, as E799 writes it)"""
    return scene(f"stage {stage} cleared", stage, [(2050, None, None, 0, "still")], 5000,
                 ram=cleared(2100) + list(ram), weapon=weapon)


def with_ram(name, ram):
    """a tests/controls script with RAM writes added"""
    with open(os.path.join(CONTROLS, name + '.txt')) as f:
        lines = f.read().splitlines()
    events = [line for line in lines[1:] if line.strip()]
    events += [f"{frame} m{address:04x} {value:02x}" for frame, address, value in ram]
    events.sort(key=lambda line: int(line.split()[0]))
    return "\n".join([lines[0]] + events) + "\n"


def scenes():
    """(name, the script's text or a tests/controls name or None for no inputs, frames or None, extra args, the
    achievements it earns); the Astaroth scenes are given the cross by the RAM, which counts as taking it"""
    yield 'attract mode', None, 12000, [], set()
    yield 'walk_right', 'walk_right', None, [], set()
    yield 'long_play', 'long_play', None, [], set()
    yield 'stage0_end', 'stage0_end', None, [], {'area1', 'untouchable'}
    yield 'dragon3', 'dragon3', None, [], {'red_arremer', 'area4'}
    yield 'no_cross5', 'no_cross5', None, [], {'no_effect', 'untouchable'}
    yield 'astaroth_first6', 'astaroth_first6', None, [], {'cross', 'loop1', 'one_credit', 'boxers'}
    yield 'astaroth6 (the ending, then the first loop again)', 'astaroth6', None, [], {
        'cross', 'true_end', 'one_credit_all', 'boxers', 'extend'}
    yield 'astaroth_first6 very difficult', 'astaroth_first6', None, ['--dsw2', f'{DSW2_DEFAULT & ~VERY_DIFFICULT:02x}'], {
        'cross', 'loop1', 'one_credit', 'boxers', 'hard'}
    yield 'astaroth_first6 unhurt', with_ram('astaroth_first6', UNHURT), None, [], {
        'cross', 'untouchable', 'loop1', 'one_credit', 'perfect_loop'}
    yield 'magician0', 'magician0', None, [], {'frog'}
    yield 'red_arremer0', 'red_arremer0', None, [], {'red_arremer'}
    yield 'play4', 'play4', None, [], {'cross'}
    yield 'weapons', 'weapons', None, [], {'armoury', 'cross'}
    yield 'ranking', 'ranking', None, [], {'extend'}
    for stage in range(4):
        yield f'stage {stage} cleared', stage_end(stage), None, [], {f'area{stage + 1}', 'untouchable'}
    yield 'stage 4 cleared with the lance', stage_end(4), None, [], {'area5', 'untouchable', 'lance_only'}
    yield 'stage 4 cleared with the dagger', stage_end(4, weapon=4), None, [], {'area5', 'untouchable'}
    yield 'stage 5 cleared with the cross', stage_end(5, weapon=3), None, [], {'area6', 'untouchable', 'cross'}
    yield 'stage 0 cleared without armour', stage_end(0, ram=[(2050, 0xAC, 1)]), None, [], {
        'area1', 'untouchable', 'boxers'}
    yield 'stage 0 cleared after a life lost', stage_end(0, ram=[(2050, 0x60, 4)]), None, [], {'area1'}
    yield 'a score of 1,000,000', stage_end(0, ram=[(2050, 0x68, 0x01)]), None, [], {
        'area1', 'untouchable', 'score100k', 'score500k', 'score1m'}


def run(program, script, frames, extra, folder):
    command = [program, '--regions', REGIONS, '--achievements', *extra]
    if script is not None:
        path = os.path.join(CONTROLS, script + '.txt') if '\n' not in script else os.path.join(folder, 'scene.txt')
        if '\n' in script:
            with open(path, 'w', newline='\n') as f:
                f.write(script)
        with open(path) as f:
            last = max(int(line.split()[0]) for line in f if line.strip() and not line.startswith('#'))
        command += ['--inputs', path]
        frames = frames or last + 1500
    command += ['--frames', str(frames)]
    done = subprocess.run(command, capture_output=True, text=True)
    if done.returncode:
        sys.exit(f'{program} failed: {" ".join(command)}\n{done.stdout}{done.stderr}')
    return [line.split()[1:] for line in done.stdout.splitlines() if line.startswith('achievement: ')]


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument('--program', default=PROGRAM)
    parser.add_argument('--verbose', action='store_true')
    args = parser.parse_args()
    failures = 0
    with tempfile.TemporaryDirectory() as folder:
        for name, script, frames, extra, expected in scenes():
            earned = run(os.path.abspath(args.program), script, frames, extra, folder)
            got = {item[0] for item in earned}
            ok = got == expected and len(earned) == len(got)
            failures += not ok
            said = ', '.join(f'{item[0]} ({item[-1]})' for item in earned) or 'nothing'
            if not ok or args.verbose:
                print(f'{"ok  " if ok else "FAIL"} {name}: {said}')
            if not ok:
                print(f'     expected: {", ".join(sorted(expected)) or "nothing"}')
    print(f'{failures} scene(s) failed' if failures else 'achievements: every scene earns what it should')
    return 1 if failures else 0


if __name__ == '__main__':
    sys.exit(main())

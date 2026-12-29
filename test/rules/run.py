#!/usr/bin/env python3
"""Runs the rules beside the original's own code, pass by pass, and compares the whole state.

usage: run.py [SEED ...]    without one, seeds 1 to 48 and 1000 to 1099
A seed gives the city, the skill, practice or a game, the dice and the keys.
From 1000 on the driver turns at the junctions. Under it the keys are random.
TE_ROM is a file with the 16K ROM of the 48K Spectrum, which the original uses.
"""
import concurrent.futures
import os
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
TOP = os.path.dirname(os.path.dirname(HERE))
OUT = os.path.join(TOP, 'build', 'test')
sys.path.insert(0, os.path.join(TOP, 'tools', 'map'))
from orig import GAME                                           # noqa: E402

PASSES = 1500


def main():
    rom = os.environ.get('TE_ROM')
    if not rom:
        sys.exit('set TE_ROM: the 16K ROM of the 48K Spectrum')
    os.makedirs(OUT, exist_ok=True)
    memory, exe = os.path.join(OUT, 'memory.bin'), os.path.join(OUT, 'rules')
    with open(memory, 'wb') as f:
        f.write(GAME.data)
    rules = os.path.join(TOP, 'src', 'rules')
    subprocess.run([os.environ.get('CC', 'cc'), '-O2', '-w', '-DHOST', '-o', exe, os.path.join(HERE, 'host.c'), os.path.join(HERE, 'z80.c'),
                    *(os.path.join(rules, f) for f in sorted(os.listdir(rules)) if f.endswith('.c'))], check=True)
    bad = 0

    def one(seed):
        r = subprocess.run([exe, memory, rom, str(seed), str(PASSES)], capture_output=True, text=True, timeout=300)
        return r.returncode, r.stdout.strip()

    with concurrent.futures.ThreadPoolExecutor(6) as pool:
        for code, text in pool.map(one, [int(a) for a in sys.argv[1:]] or [*range(1, 49), *range(1000, 1100)]):
            bad += code != 0
            print(text if code else text.split('\n')[-1])
    sys.exit(bad != 0)


if __name__ == '__main__':
    main()

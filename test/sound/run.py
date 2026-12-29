#!/usr/bin/env python3
"""Listens to the menu tune on an emulated Next: each note that the program sends to
the first AY chip has to be in the recorded sound, at its pitch.

It uses next/look.sh and its variables. ffmpeg is not needed. usage: run.py
"""
import os
import subprocess
import sys
import wave

import numpy as np

HERE = os.path.dirname(os.path.abspath(__file__))
TOP = os.path.dirname(os.path.dirname(HERE))
OUT = os.path.join(TOP, 'build', 'test', 'sound')
CONFIG = '<mameconfig version="10"><system name="tbblue"><mixer>%s</mixer></system></mameconfig>\n' % ''.join(
    '<device_volume device=":dac%d" gain="0" />' % n for n in range(4))       # the DACs would push the recording to its limit


def main():
    os.makedirs(OUT, exist_ok=True)
    with open(os.path.join(OUT, 'tbblue.cfg'), 'w') as f:
        f.write(CONFIG)
    log, sound = os.path.join(OUT, 'notes.txt'), os.path.join(OUT, 'tune.wav')
    env = dict(os.environ, TE_AY=log, TE_KEYS='1.5,1,0.2', TE_EXTRA='-wavwrite %s -cfg_directory %s' % (sound, OUT))
    subprocess.run([os.path.join(HERE, '..', 'next', 'look.sh'), 'tune', '36', os.path.join(HERE, 'ay.lua')], env=env, check=True, stdout=subprocess.DEVNULL)
    with wave.open(sound) as w:
        rate = w.getframerate()
        a = np.frombuffer(w.readframes(w.getnframes()), np.int16).reshape(-1, w.getnchannels()).astype(float).mean(1)
    notes, was = [], {}
    for line in open(log):
        t, voice, period, loud = line.split()
        t, period, loud = float(t), int(period), int(loud)
        if loud > was.get(voice, 0) + 3 and period > 1 and t + .2 < len(a) / rate:
            notes.append((t, period))
        was[voice] = loud
    size, heard = 1 << 16, 0
    for t, period in notes:
        s = a[int((t + .04) * rate):][:4000]
        power = np.abs(np.fft.rfft((s - s.mean()) * np.hanning(len(s)), size))
        k = round(1.75e6 / 16 / period * size / rate)
        near = power[k - 12:k + 13]
        off = abs(int(near.argmax()) - 12) * rate / size
        heard += near.max() > .15 * power[80:4000].max() and off < 6
    print('%d of %d notes heard' % (heard, len(notes)))
    sys.exit(len(notes) < 100 or heard < len(notes))


if __name__ == '__main__':
    main()

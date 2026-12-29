"""The original's memory as the running game has it, with the place in the file of each byte."""
import os
import sys

TOP = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
NAME = 'Turbo Esprit - Side 1.tzx'
BLOCKS = [      # offset in the file, address, length. The later one covers the earlier one
    (2015, 0x4000, 7168), (9242, 0x686B, 37305), (46578, 0xFA1E, 1100),
]


class Memory:
    def __init__(self, data):
        self.data = bytearray(65536)
        self.where = [None] * 65536
        for o, a, n in BLOCKS:
            n = min(n, 65536 - a)
            self.data[a:a + n] = data[o:o + n]
            self.where[a:a + n] = range(o, o + n)

    def __getitem__(self, a):
        return self.data[a]

    def word(self, a):
        return self.data[a] | self.data[a + 1] << 8

    def pieces(self, a, n):
        """The bytes from a on, as (offset, length) in the file."""
        out = []
        for o in self.where[a:a + n]:
            if o is None:
                raise ValueError('0x%04X is not in the file' % a)
            if out and out[-1][0] + out[-1][1] == o:
                out[-1][1] += 1
            else:
                out.append([o, 1])
        return out


def load():
    path = os.path.join(TOP, 'original', NAME)
    if not os.path.exists(path):
        sys.exit('put the original in original/: ' + NAME)
    with open(path, 'rb') as f:
        return f.read()


FILE = load()
GAME = Memory(FILE)

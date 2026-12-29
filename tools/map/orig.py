"""The original's memory, from the disk image, with the place of each byte in the file.

Tracks 1 to 20 of the disk have one sector of 6144 bytes each, in plain form. Joined, they
are one stream that the loader puts in the banks of a 128K machine, in the order of LOAD.

    python3 -I tools/map/orig.py OUT        writes 131072 bytes, bank 0 first
"""
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
DISK = os.path.join(HERE, '..', '..', 'original', 'Robocop 2.dsk')
FIRST, STEP, SIZE, TRACKS = 5376, 6400, 6144, 20
# stream offset, bank, length
LOAD = [(0x00000, 5, 0x4000), (0x04000, 2, 0x4000), (0x08000, 0, 0x1200), (0x09200, 1, 0x4000),
        (0x0D200, 3, 0x4000), (0x11200, 4, 0x4000), (0x15200, 6, 0x4000), (0x19200, 7, 0x4000)]


def place(stream):
    """the offset in the file of a byte of the stream"""
    return FIRST + stream // SIZE * STEP + stream % SIZE


class Memory:
    def __init__(self):
        with open(DISK, 'rb') as f:
            self.disk = f.read()
        self.stream = b''.join(self.disk[FIRST + t * STEP:FIRST + t * STEP + SIZE] for t in range(TRACKS))
        self.bank = [bytearray(0x4000) for _ in range(8)]
        self.at = [[None] * 0x4000 for _ in range(8)]
        for s, b, n in LOAD:
            self.bank[b][:n] = self.stream[s:s + n]
            self.at[b][:n] = [place(i) for i in range(s, s + n)]

    def view(self, page=0):
        """64K as the CPU has it with bank `page` at 0xC000. The ROM is zeros."""
        return bytearray(0x4000) + self.bank[5] + self.bank[2] + self.bank[page]


if __name__ == '__main__':
    with open(sys.argv[1], 'wb') as f:
        f.write(b''.join(Memory().bank))

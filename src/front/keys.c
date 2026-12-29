/* Which key is down, and the letter for it: from the table of the original at 9071. */
#include <z80.h>

#include "front.h"

#define ORIG_2      50
#define LETTERS     0x1071U             /* 9071 in bank 2: 8 half rows of 5 keys */

/* 0xFF when no key is down. The half row is in *port, and its bit in *mask. */
uint8_t key_down(uint8_t *port, uint8_t *mask)
{
    uint8_t row = 0xFE, n = 0, k, m, v;

    for (k = 0; k != 8; ++k) {
        v = z80_inp(((uint16_t)row << 8) | 0xFE);
        for (m = 1; m != 0x20; m <<= 1, ++n)
            if (!(v & m)) {
                *port = row;
                *mask = m;
                return n;
            }
        row = (uint8_t)(row << 1) | 1;
    }
    return 0xFF;
}

uint8_t key_letter(uint8_t n)
{
    return peek(ORIG_2, LETTERS + n);
}

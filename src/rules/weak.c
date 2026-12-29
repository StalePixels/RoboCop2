/* What a punch breaks. The stage's list has the tile and the original's routine for each
 * entry; the routine's address says what happens (docs/map.md, "The player"). */
#include "rules.h"

/* the routines of the list */
#define DOOR_16     0x7A55              /* a door on both levels, stage 0 */
#define DOOR_24     0x7A81              /* the same, stage 3 */
#define CRATE_1     0x7AAD              /* a crate: whole, cracked, broken */
#define CRATE_1B    0x7AC0
#define CRATE_2     0x7AD7
#define CRATE_2B    0x7AEA
#define CRATE_3     0x7B01
#define CRATE_3B    0x7B11
#define TARGET      0x7B2B              /* the cover of the target, stage 3 */

static void door(uint8_t *c, uint8_t left, uint8_t right)
{
    uint8_t i;

    for (i = 0; i != 3; ++i, --c) {
        c[0] = left;
        c[column] = right;
    }
}

static void crate(uint8_t *c, uint8_t a, uint8_t b, uint8_t d, uint8_t e, uint16_t points)
{
    c[0] = a;
    c[-1] = b;
    c[column - 1] = d;
    c[column] = e;
    score_add(points);
}

void punch_lands(void)
{
    const uint8_t *w = weak + 3 * punch.entry;
    uint16_t routine = w[1] | (uint16_t)w[2] << 8;
    uint8_t *c = punch.cell;

    punch.cell = 0;
    switch (routine) {
    case DOOR_16:
    case DOOR_24:
        if (*c & 2)                     /* its right half */
            c -= column;
        door(c, routine == DOOR_16 ? 0x5A : 0x3C, routine == DOOR_16 ? 0x5C : 0x3E);
        c = level ? c - stage->level_step : c + stage->level_step;
        door(c, routine == DOOR_16 ? 0x5A : 0x3C, routine == DOOR_16 ? 0x5C : 0x3E);
        break;
    case CRATE_1B:
        c -= column;
        /* fall through */
    case CRATE_1:
        crate(c, 0x3E, 0x3E, 0x40, 0x40, 0x0100);
        break;
    case CRATE_2B:
        c -= column;
        /* fall through */
    case CRATE_2:
        crate(c, 0x48, 0x48, 0x4A, 0x4A, 0x0250);
        break;
    case CRATE_3B:
        c -= column;
        /* fall through */
    case CRATE_3:
        crate(c, 0x66, 0x78, 0x78, 0x68, 0x0500);
        break;
    case TARGET:
        if (gate)
            return;
        c[0] = c[-1] = c[-2] = 0x64;
        bare = 1;
        break;
    }
}

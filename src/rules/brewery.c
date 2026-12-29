/* What only stage 3 has: hooks to hang from, falling mines, the gate, the live rail.
 * From docs/map.md, "Moving things in stage 3". */
#include "rules.h"

#define CELL(a)     map[(a) - 0xE800U]
#define RAIL        0xEC96U             /* its cell */


static uint8_t live_tile(uint8_t t)
{
    return t == 0x5C || t < 0x29;
}

static void hook_moves(hook_t *h)
{
    if (++h->count >= h->turn) {
        h->home_y = -h->home_y;
        h->count = 0;
    }
    h->x += h->home_y;
}

static void mine_falls(hook_t *m)
{
    uint8_t *cell;
    uint16_t row, col;
    uint8_t step = 4, low, left;

    if (m->state) {                     /* it explodes, then starts again */
        --m->state;
        if (m->state)
            return;
        m->y = m->home_y;
        m->count = 0;
    }
    if (m->count < 31) {
        ++m->count;
        step = (m->count >> 3) & 3;
    }
    /* the column at its left, on level B, and the row above */
    row = (uint16_t)m->y;
    row >>= 4;
    col = (uint16_t)m->x;
    col >>= 3;
    cell = map + col * column + row;
    cell -= 1 + (column >> 1);
    low = ((uint8_t)m->y - 6) & 7;
    if (!low) {
        if (live_tile(*cell)) {
            m->state = 8;
            return;
        }
    } else {
        left = 8 - low;
        if (left < step && live_tile(cell[1]))
            step = left;
    }
    m->y += step;
}

/* First in a pass: they move before all else. Only on level B. */
void hooks_pass(void)
{
    uint8_t i;

    if (!level)
        return;
    for (i = 0; i != HOOKS; ++i)
        hook_moves(hooks + i);
    for (i = 0; i != MINES; ++i)
        mine_falls(mines + i);
}

/* A mine on the player's head. 1: his pass is over. */
uint8_t mines_hit(void)
{
    hook_t *m = mines;
    int16_t dy, dx;
    uint8_t i;

    if (!level || shield)
        return 0;
    for (i = 0; i != MINES; ++i, ++m) {
        if (m->state)
            continue;
        dy = m->y - play.cam_y - 0x4C;
        dx = m->x - play.cam_x - 0x3C;
        if (dy < 0 || dy >= 5 || dx < 0 || dx >= 10)
            continue;
        hurt(2);
        if (dying)
            return 1;
        m->state = 8;
        play.swap_left = 250;
        play.swapped ^= 1;
        return 1;
    }
    return 0;
}

/* The player's hands on a hook. 1: he hangs, and the pass of the player is over. */
uint8_t hangs(uint8_t keys)
{
    hook_t *h = hooks;
    int16_t dy, dx;
    uint8_t i;

    if (!level || hanging || play.fall)
        return 0;
    for (i = 0; i != HOOKS; ++i, ++h) {
        dy = h->y - (32 - h->length) - play.cam_y - 0x4C;
        dx = h->x - play.cam_x;
        if (dy < 0)
            dy = -dy;
        if (dy < 5 && dx >= 0x40 && dx < 0x44)
            break;
    }
    if (i == HOOKS)
        return 0;
    play.jump = 0;
    play.belt = 1;
    play.body = 9;
    player_drag((int8_t)h->home_y);
    if ((keys & (K_UP | K_FIRE)) == K_UP) {
        play.jump_on = 1;
        start_leap();
        hanging = 1;
    }
    swing = (swing + 1) & 0xFF;
    i = (swing >> 1) & 3;
    play.legs = 5 + THERE_AND_BACK(i);
    reel = (reel + 1) & 3;
    if (!reel && h->length < 32) {
        ++h->length;
        if (h->length & 1)
            player_lower(2);
    }
    return 1;
}

void hooks_wind(void)
{
    uint8_t i;

    for (i = 0; i != HOOKS; ++i)
        hooks[i].length = 10;
}

/* The gate: each step turns four cells of two rows over, on both levels. */
static void turn_over(uint8_t *c)
{
    uint8_t i;

    for (i = 0; i != 4; ++i, c += column)
        *c ^= 0xC0;
}

static void gate_step(void)
{
    uint8_t *a, *b;
    uint8_t n = 4, k;

    if (gate_moves == 1) {
        --gate;
        a = &CELL(0xEEC8) + 4 * gate - 1;
        k = 3 - gate;
    } else {
        a = &CELL(0xEEC8) + 4 * gate - 1;
        ++gate;
        k = 4 - gate;
    }
    b = &CELL(0xEC58) + 4 * k;
    if (k == 3) {
        ++a;
        n = 3;
    }
    for (; n; --n, ++a, ++b) {
        turn_over(b);
        turn_over(a);
    }
    gate_moves = 0;
}

void brewery_pass(void)
{
    if (gate_moves)
        gate_step();
    if (rail_off)
        return;
    if (gate)
        CELL(RAIL) = 0x5C;
    else {
        CELL(RAIL) = (rail_turn & 1) ? 0x9C : 0x9E;
        rail_turn = (uint8_t)(rail_turn >> 1) | (uint8_t)(rail_turn << 7);
    }
}

/* He steps on the rail's switch. */
void rail_step(uint8_t *at)
{
    if (at[-1] != 0x9E)
        return;
    at[-1] = 0x9C;
    rail_off = 0x9C;
    CELL(0xEBD3) = 0x48;
    CELL(0xEC03) = 0x4C;
}

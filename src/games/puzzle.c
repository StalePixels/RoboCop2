/* The puzzle: he walks over a field that burns away behind him, and turns its rows and
 * columns while he holds fire. */
#include <string.h>
#include "games.h"

void puzzle_round(const uint8_t *cells, uint8_t goals, uint8_t time)
{
    memcpy(puzzle.cell, cells, FIELD);
    memset(puzzle.wait, 0, FIELD);
    puzzle.x = 5;
    puzzle.y = 4;
    puzzle.goals = goals;
    puzzle.got = 0;
    puzzle.time = time;
}

static uint8_t here(void)
{
    return puzzle.y * FIELD_W + puzzle.x;
}

static void burn(void)
{
    uint8_t i, c;

    for (i = 0; i != FIELD; ++i) {
        c = puzzle.cell[i];
        if (c < CELL_BURNS)
            continue;
        if (puzzle.wait[i]) {
            --puzzle.wait[i];
            if (!(puzzle.wait[i] & 0x80))
                continue;
        }
        puzzle.wait[i] = 3;
        puzzle.cell[i] = c < 0x32 ? c + 16 : CELL_GONE;
    }
}

static uint8_t step_on(void)
{
    uint8_t i = here(), c = puzzle.cell[i], n;

    if (c >= CELL_BURNS)
        return P_GO;
    if (c > CELL_TRAP) {
        puzzle.cell[i] = c + 16;
        puzzle.wait[i] = 13;
        score_add(0x0500);
        return P_GO;
    }
    if (c == CELL_TRAP)
        return P_AGAIN;
    puzzle.cell[i] = 0x20;
    sound_ask(10);
    for (n = 0; n != 10; ++n)
        score_add(0x5000);
    if (++puzzle.got < puzzle.goals)
        return P_GO;
    score_add(0x2000);
    return puzzle.round++ == puzzle.last ? P_WON : P_NEXT;
}

static uint8_t is_free(uint8_t i)
{
    return puzzle.cell[i] < CELL_BURNS;
}

/* 1 when the key has gone down since the last look at it. */
static uint8_t tapped(uint8_t keys, uint8_t key)
{
    if (!(keys & key)) {
        puzzle.held &= (uint8_t)~key;
        return 0;
    }
    if (puzzle.held & key)
        return 0;
    puzzle.held |= key;
    return 1;
}

/* One step for each press, and one in a pass. */
static void walk(uint8_t keys)
{
    uint8_t i = here();

    if (tapped(keys, K_UP)) {
        if (puzzle.y && is_free(i - FIELD_W)) {
            --puzzle.y;
            return;
        }
    } else if (tapped(keys, K_DOWN)) {
        if (puzzle.y != FIELD_H - 1 && is_free(i + FIELD_W)) {
            ++puzzle.y;
            return;
        }
    }
    if (tapped(keys, K_LEFT)) {
        if (puzzle.x && is_free(i - 1))
            --puzzle.x;
    } else if (tapped(keys, K_RIGHT) && puzzle.x != FIELD_W - 1 && is_free(i + 1))
        ++puzzle.x;
}

/* A line of n cells moves by one, and the first goes to the end. */
static void turn(uint8_t from, int8_t step, uint8_t n)
{
    uint8_t first = puzzle.cell[from];

    for (; n; --n, from += step)
        puzzle.cell[from] = puzzle.cell[(uint8_t)(from + step)];
    puzzle.cell[from] = first;
}

static void turn_field(uint8_t keys)
{
    uint8_t row = puzzle.y * FIELD_W;

    if (tapped(keys, K_UP))
        turn(puzzle.x, FIELD_W, FIELD_H - 1);
    if (tapped(keys, K_DOWN))
        turn(puzzle.x + FIELD_W * (FIELD_H - 1), -FIELD_W, FIELD_H - 1);
    if (tapped(keys, K_LEFT))
        turn(row, 1, FIELD_W - 1);
    if (tapped(keys, K_RIGHT))
        turn(row + FIELD_W - 1, -1, FIELD_W - 1);
}

uint8_t puzzle_pass(uint8_t keys)
{
    uint8_t r = step_on();

    if (r != P_GO)
        return r;
    if (keys & K_FIRE)
        turn_field(keys);
    else
        walk(keys);
    burn();
    if (++puzzle.ticks == 25) {
        puzzle.ticks = 0;
        if (puzzle.time & 15)
            --puzzle.time;
        else
            puzzle.time -= 7;
    }
    return puzzle.time ? P_GO : P_LOST;
}

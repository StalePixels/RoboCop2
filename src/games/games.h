/* The rules of the puzzle and of the shooting range (docs/map.md). State only, no drawing. */
#ifndef GAMES_H
#define GAMES_H

#include <stdint.h>
#include "../rules/rules.h"

/* --- the puzzle: 11 x 8 cells --- */
#define FIELD_W     11
#define FIELD_H     8
#define FIELD       (FIELD_W * FIELD_H)
#define CELL_GOAL   0
#define CELL_TRAP   1
#define CELL_BURNS  0x12                /* from here on: it burns away, no way through */
#define CELL_GONE   0x42

#define P_GO        0
#define P_AGAIN     1                   /* a trap: the same round once more */
#define P_NEXT      2                   /* all goals: the next round */
#define P_WON       3
#define P_LOST      4                   /* no time left */

typedef struct {
    uint8_t cell[FIELD];
    uint8_t wait[FIELD];                /* passes to the next step of a cell that burns */
    uint8_t x, y;                       /* the cursor, in cells */
    uint8_t round, last;                /* 0 to 3 or 4 to 7 */
    uint8_t goals, got;                 /* of this round */
    uint8_t time;                       /* BCD */
    uint8_t ticks;                      /* 25 passes for each */
    uint8_t held;                       /* K_* that have turned the field already */
} puzzle_t;

extern puzzle_t puzzle;
void puzzle_round(const uint8_t *cells, uint8_t goals, uint8_t time);
uint8_t puzzle_pass(uint8_t keys);      /* a P_* */

/* --- the shooting range --- */
#define TARGETS     5
#define ORDER       52                  /* targets in the original's list */
#define CIVILIAN    2                   /* bit of a kind */

typedef struct {
    uint8_t kind;                       /* the picture, 0xFF: none. 16 on: it is hit */
    uint8_t x, y;                       /* 8 pixels, pixels: its bottom left corner */
    uint8_t wait;                       /* passes to its next step */
    uint8_t step;                       /* 0 comes up, 1 is up, 2 goes down */
    int8_t to_side;                     /* cells that the full picture stands to the side */
} target_t;

typedef struct {
    target_t target[TARGETS];
    uint8_t next, wait;                 /* the next in the order, passes until it comes */
    uint8_t x, y;                       /* the aim: 8 pixels, pixels */
    uint8_t shot_x, shot_y, shot;       /* the mark of a shot, and if one is under way */
    uint16_t shots, enemies, civilians, came, missed;
} range_t;

extern range_t range;
extern const uint8_t *range_order;      /* 52 x kind, x, y, side */
extern const uint8_t *range_sizes;      /* 22 x address, height, width */
void range_begin(uint8_t first);
void range_pass(uint8_t keys);
uint8_t range_rating(void);             /* 0 to 100 */

#endif

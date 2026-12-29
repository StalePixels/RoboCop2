/* The rules of a platform stage. They change the state and draw nothing.
 * One call of rules_pass is one pass of the original, 3/50 s. */
#ifndef RULES_H
#define RULES_H

#include <stdint.h>

/* the keys */
#define K_LEFT  0x01
#define K_RIGHT 0x02
#define K_UP    0x04
#define K_DOWN  0x08
#define K_FIRE  0x10

#define LEFT    0x80                    /* facing */

/* the numbers of a stage, as the original has them (docs/map.md, "The player") */
typedef struct {
    uint8_t floor;                      /* tiles below this are floor */
    uint8_t door_step;
    uint8_t solid_too;                  /* one more tile to stand on */
    uint8_t wall, wall_end;
    uint8_t door, lift, lift_top;
    uint8_t level_step;
    int16_t to_left, to_right;          /* cells from one column to the next */
    uint8_t deadly, one_way;
    uint8_t crack[6];
    uint8_t belt_left, belt_left_end, belt_right, belt_right_end;
    uint8_t swap;
    uint8_t switch_off, switch_on, target;
    uint8_t warm_a, warm_b;             /* walls that a punch breaks: with thermograph */
    uint8_t cold_a, cold_b;             /* and without */
    uint8_t warm_step;
    uint8_t rest[2];
    uint8_t door_2;                     /* a door has one of two tiles */
} stage_t;

typedef struct {
    int16_t cam_x;                      /* in 2 pixels */
    int16_t cam_y;                      /* in pixels */
    uint8_t x, y;                       /* the player on the screen: 2 pixels, pixels */
    uint8_t face;
    uint8_t legs, body;                 /* sprite codes */
    uint8_t jump, fall, crouch;         /* passes */
    uint8_t up, down;                   /* passes of a lift that are left */
    uint8_t belt;                       /* 1 left, 2 right */
    uint8_t walk;                       /* the step, 0 to 15 */
    uint8_t pose, pose_left;
    uint8_t jump_on;                    /* the jump goes forward */
    uint8_t lifts_on, safe;             /* switches */
    uint8_t swapped, swap_left;
    uint8_t dead;                       /* the player dies in this pass */
    uint8_t no_lift;                    /* the message about the lifts */
    uint8_t clock[3], ticks;            /* minutes, tens, seconds, as digits */
    uint8_t time_up;
} play_t;

/* A thing on the screen: 32 bytes, in the order of the original. */
typedef struct {
    uint8_t code;                       /* the sprite, 0xFF: not there */
    uint8_t x, y;                       /* 2 pixels, pixels; both wrap */
    int8_t dx, dy;
    uint8_t frame;
    uint8_t face;
    uint8_t shot_face;
    uint8_t state;                      /* not 0: it explodes or dies */
    uint8_t spare;
    uint8_t how[2];                     /* the original's routine that moves it */
    uint8_t how_hit[2];                 /* and the one for its last hit */
    uint8_t dead_code;                  /* 0xFF: as it was */
    int8_t shot_y;                      /* where its shots start */
    uint8_t shot_16;
    uint8_t how_dead[2];
    uint8_t hits;
    uint8_t body_left, body_right;      /* x of the body by the face */
    uint8_t stays;                      /* not 0: the camera does not move it */
    uint8_t hostage;                    /* not 0: worth an arrest */
    uint8_t shot_left, shot_right;
    int8_t shot_dy;
    uint8_t shot_code;
    uint8_t wait;
    uint8_t entry[2];                   /* its place in the list of the stage */
    uint8_t last;
} thing_t;

#define NONE        0xFF
#define SHOTS       12                  /* 6 of the player, 6 of the enemies */
#define MEN         8                   /* legs, body, three times; the pick-up; a spare */
#define PICK_UP     6

typedef struct {
    uint8_t left;                       /* passes of the punch, 0: none */
    uint8_t high;                       /* it is at the wall behind the head */
    uint8_t *cell;                      /* the tile that breaks, or 0 */
    uint8_t entry;                      /* its place in the stage's list */
} punch_t;

extern thing_t shots[SHOTS];
extern thing_t men[MEN];
extern punch_t punch;
extern uint8_t gun;                     /* 0, 1 three shots, 3 six shots */
extern uint8_t ammo[4];                 /* BCD, by `gun` */
extern const uint8_t *gun_table;        /* 6 x 7 rows: dx, dy, y, x */
extern const uint8_t *weak;             /* tiles that a punch breaks: 3 bytes each */
extern uint8_t weak_count;
extern int8_t moved_x, moved_y;         /* the camera in this pass */
extern uint8_t sound_wanted;            /* 0xFF: none */

extern uint8_t score[4];                 /* BCD, high first */
extern uint8_t beam;                     /* the step of the beam of stage 0, 0 to 15 */
extern const uint8_t *beam_tiles;       /* 16 x 3 */
#define BEAM_CELL   0x960               /* its place in the map */

void beam_pass(void);

extern uint8_t gate;                     /* rows of the gate of stage 3 that are closed */
extern uint8_t bare;                     /* the target of stage 3 can be hit */

/* the sources of random numbers: the test gives each one the original's value */
#define R_SPEED     0
#define R_DROP      1
#define R_WHAT      2
#define R_CROWD     3
#define R_BOSS      4
#define R_BOSS_2    5
#define R_BOSS_3    6
#define R_BOSS_4    7
#define R_PLACE     8
#define SOURCES     9
uint8_t chance(uint8_t source);

extern uint8_t stage_n;                 /* 0, 3, 6 */
extern uint8_t energy;                  /* 32 at most */
extern uint8_t shield;                  /* passes in which nothing hurts */
extern uint8_t arrest;                  /* a hostage is near: the arrow shows */
extern uint8_t arrests;
extern uint8_t lives;
extern uint8_t dying;                   /* passes of the fall, 0: he lives */
extern uint8_t boss;
extern uint8_t rise;                    /* sum of the camera's dy since the last landing */
extern uint8_t late, early;             /* seconds that a hit or a pick-up takes or gives */
extern uint8_t spawn_flip;              /* bit 0: the next man goes at double speed */
extern int8_t man_way;                  /* the way of the men of two of the movements */
extern uint8_t drop_wait, drop_n;       /* passes and the place in the order of pick-ups */
extern uint8_t shoot_turn;              /* one pass of four */
extern uint8_t gun_16[1];               /* of the men who stand, 32 passes */

/* the original's tables */
extern uint8_t *spawns;                 /* 6 bytes each; the rules mark them */
extern uint8_t spawn_count;
extern const uint8_t *bank0;            /* 0xF780 to 0xFF5F of the original */
extern const uint8_t *moves;            /* 19 words at 0x98D4 */
extern const uint8_t *sprite_sizes;     /* 0xC000 of bank 4 */
extern const uint8_t *drops;            /* 32 codes at 0xA0B0 */
extern const uint8_t *gun_ammo;         /* 4 at 0xA0F5 */

extern uint8_t body_x, body_y;          /* the player's body on the screen */

/* what happened in a pass that the program outside the rules must act on */
#define E_DOOR      1                   /* the player went through a door */
#define E_LOST      2                   /* the fall is over */
#define E_WON       3                   /* the target has exploded */
#define E_NO_LIFT   4                   /* the message about the lifts */
#define E_WARM      5                   /* the first thermograph: its message */
#define E_CODE      6                   /* the lift asks for a number */
extern uint8_t event;

#define THERE_AND_BACK(n)  ((n) == 3 ? 1 : (n))     /* 0, 1, 2, 1: the steps of a picture */
#define C_BLAST     0xC4                /* an explosion, 3 sizes */
extern const uint8_t aim_code[4];
extern const int8_t aim_x[4];
extern uint8_t blast;                   /* passes until the target has exploded */
extern uint8_t blast_shot;              /* the shot that hit it */
extern uint16_t warm;                   /* passes of the thermograph */
extern uint8_t warm_told;
extern uint8_t bits, bits_before;       /* the switches of stage 3 */
extern uint8_t gate_moves;              /* 1 opens, 2 closes */
extern const uint8_t *switch_list_on, *switch_list_off; /* 14 x cell, routine */

typedef struct {                        /* where a lost life starts again */
    int16_t cam_x, cam_y;
    uint8_t y, level;
} place_t;
extern place_t place;
void place_save(void);
void place_load(void);

/* stage 3: a hook or a falling mine, 13 bytes in the order of the original */
typedef struct {
    int16_t y, x;                       /* in the map: pixels, 2 pixels */
    uint8_t count;                      /* passes since it turned, or since it fell */
    uint8_t length;                     /* of a hook's rope that is out */
    uint8_t spare[3];
    int16_t home_y;                     /* where a mine starts. A hook: its dx */
    uint8_t turn;                       /* a hook turns after so many passes */
    uint8_t state;                      /* a mine: passes of its explosion */
} hook_t;
#define HOOKS       4
#define MINES       21
extern hook_t *hooks, *mines;
extern uint8_t rail_off, rail_turn;
extern uint8_t hanging;                 /* he has jumped off a hook, until he lands */
extern uint8_t swing, reel;
/* stage 6 */
extern uint8_t *codes;                  /* 7 bytes for each lift: solved, column, series, answer */
extern const uint8_t *crowd;            /* movement and type of the enemies: 16, 9, 9 */
extern const uint8_t *glow_cells;       /* 19 addresses */
extern uint8_t glow_turn, finale;
extern uint8_t weak_aim, weak_turn;     /* a bad result of the range: every second hit counts */
extern uint8_t boss_act;                /* which of his ways to fight, 0 to 6 */
extern uint8_t boss_choice[4], boss_ready, boss_rest, boss_push, boss_leap, boss_falls;
extern uint8_t boss_count, boss_gun, boss_aim, boss_out_left, boss_out_right;
extern int8_t boss_to, boss_from, boss_keep_to, boss_keep_from;
void civic_pass(void);
void civic_spawn(void);
uint8_t *code_row(void);
uint8_t code_answer(uint8_t n);
void boss_pass(thing_t *t);
void boss_down(thing_t *t);
void finale_pass(void);
uint8_t man_shoots(thing_t *t);

void hooks_pass(void);
void hooks_wind(void);
uint8_t mines_hit(void);
uint8_t hangs(uint8_t keys);
void brewery_pass(void);
void rail_step(uint8_t *at);
void player_drag(int8_t dx);
void player_lower(int8_t dy);
void start_leap(void);

void warm_pass(void);
void blast_pass(void);
uint8_t shot_at_switch(thing_t *t);     /* 1: the shot is used up */
void stage_begin(void);
void life_start(void);
void stage_clear(void);                 /* no things, all men can come again */
void crack(uint8_t *at, const uint8_t *numbers);
uint8_t cracks(uint8_t tile, const uint8_t *numbers);
void thermograph(void);
void hurt(uint8_t n);
void hit_man(uint8_t i);
void spawn_pass(void);
void men_pass(void);
void drop_pass(void);
void pick_up_pass(void);
void bodies_pass(void);
void hits_pass(void);
void shot_hits_pass(void);
void score_add(uint16_t bcd);
void sound_ask(uint8_t n);
void things_follow(void);               /* first in a pass: the camera has moved */
void shots_pass(void);
void attack_pass(uint8_t keys);
uint8_t *cell_at(uint8_t x, uint8_t y);
uint8_t *cell_ahead(void);
uint8_t *cell_behind(void);
void punch_lands(void);                 /* the tile breaks: weak.c */

extern play_t play;
extern const stage_t *stage;
extern const int8_t *jump_steps;        /* 21 words, the last pass first */
extern uint16_t map_size;
extern uint8_t *map;                    /* the stage's map */
extern uint8_t column;                  /* cells in a column */
extern uint8_t level;                   /* offset of the level in a column */

void rules_pass(uint8_t keys);           /* all of these, in the original's order */
void player_feel(void);                 /* before the map changes in a pass */
void player_pass(uint8_t keys);
void clock_pass(void);

#endif

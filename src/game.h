/* The program around the rules: pages, the loop, and what the banks share. */
#ifndef GAME_H
#define GAME_H

#include <stdint.h>

#define BANK_RULES      16
#define BANK_VIEW       17

/* 8K pages. 48 to 107 are in gfx/pictures.json. */
#define PAGE_STAGE      24              /* at 0x4000 in play: map and tables */
#define PAGE_HUD        25              /* font and small pictures */
#define PAGE_WORLD      18              /* Layer 2, 6 pages */
#define BANK_WORLD      9               /* the same as a 16K bank, a plain number for NextReg macros */
#define PAGE_PANEL      108             /* Layer 2, 6 pages: bank 54 */
#define PAGE_SECOND     216             /* Layer 2, 6 pages: the second screen of the range */
#define PAGE_TILES      114             /* sprite tiles, 4 bits a pixel */

/* page PAGE_STAGE */
#define STAGE_MAP       0x4000U
#define STAGE_BANK0     0x5000U         /* 0xF780 to 0xFF5F of the original */
#define STAGE_SPAWNS    0x5800U
#define STAGE_SIZES     0x5A20U         /* the sprite table */
#define STAGE_SMALL     0x5D40U         /* the small tables, one after the other */

#define TILES_MAX       640             /* sprite tiles in RAM */
#define CODES           0xC7

typedef struct {
    uint16_t first;                     /* its first tile */
    uint8_t cols, rows;                 /* 0: no such picture */
    uint8_t w, h;                       /* pixels */
    uint8_t colours;                    /* its group of the sprite palette, in bits 4 to 7 */
} cut_t;

extern cut_t cuts[CODES];
extern uint8_t slot_of[TILES_MAX];      /* the tile's place in pattern RAM, 0xFF: none */
extern volatile uint8_t frames;         /* counts interrupts */
extern uint8_t curtain;                 /* 0 open, to 63 closed */
extern uint8_t code_given;
extern uint8_t keys;                    /* K_* of rules.h */
extern uint8_t part;                    /* how far we are from the last pass to the next, of 18 */
extern uint8_t new_place;               /* the next picture does not glide from the last */

/* sound: the game asks, and the frame interrupt plays */
#define PAGE_AUDIO      31
#define NO_SOUND        0xFF
#define SILENCE         0xFE
extern volatile uint8_t ask_tune, ask_effect;
extern volatile uint8_t tune_plays;     /* 0 when the tune has ended */
extern uint8_t is_60hz;
void *sound_frame(void);

/* bank rules */
void *rules_open(void);                 /* the start of stage_n */
void *rules_run(void);
void *rules_code(void);                 /* code_given is the answer for a lift */

/* bank front */
#define BANK_FRONT      18
#define M_ORDERS        0               /* before a stage */
#define M_WON           1
#define M_LOST          2               /* no life left */
#define M_LATE          3               /* no time left */
#define M_ENDING        4
#define M_CODE          5
#define M_NO_LIFT       6
#define M_WARM          7
extern uint8_t message, game_over, game_goes_on, continues, outcome;

void *puzzle_play(void);
void *range_play(void);
void *menu_run(void);
void *message_show(void);

/* bank view */
void *view_resume(void);                /* the picture again after a message */
void *data_load(void);                  /* all data of the original, once; returns an SPO_ value */
void *stage_open(void);                 /* the picture of stage_n */
void *view_look(void);                  /* after a pass: what is where */
void *view_make(void);                  /* the next picture */
void *view_show(void);                  /* after line 128: pattern RAM, sprites, scroll */

#endif

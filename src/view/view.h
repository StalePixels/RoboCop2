/* Bank view: how the state looks. It never changes the state. */
#ifndef VIEW_H
#define VIEW_H

#include <stdint.h>
#include "../game.h"
#include "../rules/rules.h"

#define DATA_AT     0x6000U             /* slot 3: pixels to read */
#define DRAW_AT     0x2000U             /* slot 1: the page to draw in */

#define BIG_CODES   0x38                /* below: pictures of bank 1 */

/* the first of the four copies that are moved by 0, 2, 4, 6 pixels */
#define HAS_COPIES(c)   ((c) >= 0x18)

#define LOOKS       (2 + SHOTS + MEN + HOOKS + MINES)
#define SLOTS       128                 /* tiles in pattern RAM */
#define SPRITES     128
#define RING_W      16
#define RING_H      12

typedef struct {
    uint8_t code;                       /* NONE: not there */
    uint8_t mirror;
    int16_t x, y;                       /* its top left corner in the world, pixels */
} look_t;

/* all of these are in main memory, src/view_state.c */
extern look_t looks[2][LOOKS];
extern look_t *was, *now;               /* after the last pass but one, and the last */
extern uint8_t *attr_at;                /* where the next sprite goes in attr */
extern uint8_t share;                   /* the part of a way that is done, of 256 */
extern int16_t was_cam_x, was_cam_y, now_cam_x, now_cam_y;
extern uint8_t flicker;
extern uint16_t owner[SLOTS];           /* the tile in each place of pattern RAM */
extern uint8_t used[SLOTS];             /* the picture that used it last */
extern uint8_t stamp, hand;
extern uint16_t fresh_tile[SLOTS];
extern uint8_t fresh_slot[SLOTS], fresh;
extern uint8_t attr[SPRITES][5];
extern uint8_t count, count_before;
extern uint8_t has_tile[RING_H][RING_W];        /* what each place of the ring shows */
extern uint8_t has_turn[RING_H][RING_W];        /* which turn of the ring it was drawn for */
extern uint8_t seen_col, seen_row, look_again;
#define COPPER_LIST 14
extern uint16_t copper_list[COPPER_LIST];

extern uint8_t had_clock[3], had_score[4], had_ammo[2];     /* what the panel shows now */
extern uint8_t had_clock_colour;
extern uint8_t had_lives, had_arrests, had_energy, had_light, had_label;

extern uint8_t tile_page[3];            /* pages with 32 tiles of the map each */
extern int16_t cam_px, cam_py;          /* the camera of the next picture, in pixels */

void world_forget(void);
void world_draw(void);
void things_look(void);
void things_place(void);
void things_send(void);
void things_forget(void);

/* byte 3 of a row of the sprite table: the width, and bit 7 for the way it faces */
#define STAGE_SIZE_BYTE(c)  (((const uint8_t *)STAGE_SIZES)[4 * (uint16_t)(c) + 3])
void panel_open(void);
void panel_draw(void);

#define FIXED       24                  /* sprites 0 to 23: borders, energy bar, lights and label */
#define CACHE       118                 /* places 0 to 117 of pattern RAM are the cache */

/* codes that the original does not use, for its pictures with no code */
#define C_HOOK      0x6B
#define C_MINE      0x7B
#define C_BURST     0xC1
void tile_copy(const void *src, void *dst) __z88dk_callee;

#endif

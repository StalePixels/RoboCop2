/* Bank front: every screen that is not a platform stage. They draw on one Layer 2 screen of
 * 256 x 192. Slots 2 and 3 have the original's bank 5, so its addresses are right as they are. */
#ifndef FRONT_H
#define FRONT_H

#include <stdint.h>
#include "../game.h"
#include "../rules/rules.h"
#include "../games/games.h"

#define TEXT(a)     ((const uint8_t *)(a))      /* a text of the original, 0x4000 to 0x7FFF */

/* paint.c */
extern uint8_t draw_page;               /* the first page of the screen that they draw on */
void screen_open(void);                 /* black, no scroll, no sprites, no copper */
void screen_close(void);
void box(uint8_t x, uint8_t y, uint8_t w, uint8_t h, uint8_t colour);
void eight_pixels(uint8_t x, uint8_t y, uint8_t b, uint8_t ink, uint8_t paper);     /* 8 pixels */
uint8_t zx_colour(uint8_t attribute, uint8_t set);      /* the colour of ink or paper */
/* rows of the original in page `page`, from offset `from`, w bytes wide; `with` gives an
 * attribute for each cell, `cells` bytes to a row, or 0: all in `attribute` */
void picture(uint8_t x, uint8_t y, uint8_t w, uint8_t h, uint8_t page, uint16_t from, uint8_t attribute);
void attributes(uint8_t page, uint16_t from, uint8_t cells, uint8_t rows, uint8_t *to);
void picture_in(uint8_t x, uint8_t y, uint8_t w, uint8_t h, uint8_t page, uint16_t from, const uint8_t *with);
void finished(uint8_t x, uint8_t y, uint16_t n);         /* a picture of gfx/pictures.json */
void wait_frames(uint8_t n);
uint8_t fire_or_wait(uint8_t n);        /* 1 when fire is pressed within n frames */
void wait_no_key(void);
uint8_t peek(uint8_t page, uint16_t from);

/* text.c: the original's texts have codes for colour, place and size */
extern uint8_t text_x, text_y, text_colour, text_tall;
void text_at(uint8_t x, uint8_t y, const uint8_t *text);        /* x in 8 pixels */
void text_go(const uint8_t *text);
void text_char(uint8_t c);
void text_bcd(uint8_t v);
void text_number(uint16_t v, uint8_t digits);

extern uint8_t text_slow;                /* frames for each character */
extern uint8_t text_one_colour;         /* 1: the colours in a text do not count */

/* panel.c */
void panel_screen(void);                /* black, with the panel at rows 128 to 191 */
void panel_values(void);                /* time, score and lives that have changed */
extern uint8_t clock_colour;            /* an attribute */
void panel_twin(void);                  /* the second screen has the same panel now */
void heading(void);
void copyright(void);
void sides(void);                       /* the borders of the play area */

/* main memory for this bank: src/games_state.c and main.c */
extern uint8_t shown[FIELD];            /* the cells as they are on the screen */
extern uint8_t found[8];                /* the columns of the face that he remembers */
extern uint8_t scratch[256];
extern uint8_t range_sizes_here[88], range_order_here[208];

extern uint8_t control[12], use_stick;  /* the keys: port, mask for up, down, left, right, fire, pause */
extern uint8_t code_view[7], code_given;/* the row of a lift's code, and what the player says */

uint8_t key_down(uint8_t *port, uint8_t *mask);
uint8_t key_letter(uint8_t n);
void clock_open(void);                  /* the time of stage_n */
uint8_t keys_now(void);


#endif

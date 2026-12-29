/* The memory of the view, in main memory. */
#include "view/view.h"

look_t looks[2][LOOKS];
look_t *was, *now;
uint8_t *attr_at;
uint8_t share;
int16_t was_cam_x, was_cam_y, now_cam_x, now_cam_y;
uint8_t flicker;
uint16_t owner[SLOTS];
uint8_t used[SLOTS];
uint8_t stamp, hand;
uint16_t fresh_tile[SLOTS];
uint8_t fresh_slot[SLOTS], fresh;
uint8_t attr[SPRITES][5];
uint8_t count, count_before;
uint8_t has_tile[RING_H][RING_W];
uint8_t has_turn[RING_H][RING_W];
uint8_t seen_col, seen_row, look_again;
uint16_t copper_list[COPPER_LIST];
uint8_t curtain;
uint8_t tile_page[3];
int16_t cam_px, cam_py;

/* what the panel shows now */
uint8_t had_clock[3], had_score[4], had_ammo[2];
uint8_t had_clock_colour;
uint8_t had_lives, had_arrests, had_energy, had_light, had_label;

/* The map on Layer 2: a ring of 16 by 12 tiles. The hardware scrolls it, and only tiles that
 * come into view or change are drawn. */
#include <arch/zxn.h>
#include <string.h>

#include "copper/copper.h"
#include "mem/mem.h"
#include "view.h"

#define SEEN_W      15                  /* tiles in view, with a part at each side */
#define SEEN_H      9



/* 16 x 16 pixels to a Layer 2 page. */
void tile_copy(const void *src, void *dst) __naked __z88dk_callee
{
    (void)src;
    (void)dst;
    __asm
        pop bc
        pop hl
        pop de
        push bc
        ld a, 16
    tile_copy_row:
        ldi
        ldi
        ldi
        ldi
        ldi
        ldi
        ldi
        ldi
        ldi
        ldi
        ldi
        ldi
        ldi
        ldi
        ldi
        ldi
        add de, 240
        dec a
        jr nz, tile_copy_row
        ret
    __endasm;
}

void world_forget(void)
{
    memset(has_tile, 0xFF, sizeof has_tile);    /* no map has this value */
    seen_col = 0xFF;                    /* so the next picture looks at all of it */
}

static void draw_tile(uint8_t y, uint8_t i, uint8_t t)
{
    uint8_t k = t >> 1;

    sp_mmu_slot_map(3, tile_page[k >> 5]);
    sp_mmu_slot_map(1, PAGE_WORLD + (y >> 1));
    tile_copy((const void *)(DATA_AT + ((uint16_t)(k & 31) << 8)),
              (void *)(DRAW_AT + ((y & 1) ? 0x1000 : 0) + (i << 4)));
}

/* Draws what the ring does not have yet. A place of the ring has the right tile when the value
 * is right, and when it was drawn for this column and row and not for one 16 or 12 away. */
static void world_scan(uint8_t col0, uint8_t row0)
{
    const uint8_t *cell, *line = map + level + row0 + (uint16_t)col0 * column;
    uint8_t *tile, *turn;
    uint8_t r, c, i, y = row0 % RING_H, high = (row0 / RING_H) << 4, now_turn;

    for (r = SEEN_H; r; --r, ++line) {
        cell = line;
        i = col0 & (RING_W - 1);
        now_turn = high | (col0 >> 4);
        tile = has_tile[y] + i;
        turn = has_turn[y] + i;
        for (c = SEEN_W; c; --c, cell += column) {
            if (*tile != *cell || *turn != now_turn) {
                *tile = *cell;
                *turn = now_turn;
                draw_tile(y, i, *cell);
            }
            ++tile;
            ++turn;
            if (++i == RING_W) {
                i = 0;
                tile -= RING_W;
                turn -= RING_W;
                ++now_turn;
            }
        }
        if (++y == RING_H) {
            y = 0;
            high += 0x10;
        }
    }
}

void world_draw(void)
{
    uint8_t col0 = (uint8_t)(cam_px >> 4), row0 = (uint8_t)(cam_py >> 4);
    uint8_t sy;

    /* The map can change in a pass. The picture right after one has the most to do, so the look
     * for changes waits for the next, unless new tiles come into view. */
    if (col0 != seen_col || row0 != seen_row || (look_again && part >= 5)) {
        seen_col = col0;
        seen_row = row0;
        look_again = 0;
        world_scan(col0, row0);
    }
    /* below line 127 the panel, and the world again before the next picture */
    sy = (uint8_t)(cam_py % 192);
    copper_list[0] = SP_COPPER_WAIT(127, 40);
    copper_list[1] = SP_COPPER_MOVE(REG_LAYER_2_RAM_BANK, PAGE_PANEL / 2);
    copper_list[2] = SP_COPPER_MOVE(REG_LAYER_2_OFFSET_X, 0);
    copper_list[3] = SP_COPPER_MOVE(REG_LAYER_2_OFFSET_Y, 0);
    copper_list[4] = SP_COPPER_MOVE(REG_CLIP_WINDOW_CONTROL, 0x01);
    copper_list[5] = SP_COPPER_MOVE(REG_CLIP_WINDOW_LAYER_2, 0);
    copper_list[6] = SP_COPPER_MOVE(REG_CLIP_WINDOW_LAYER_2, 255);
    copper_list[7] = SP_COPPER_WAIT(192, 0);
    copper_list[8] = SP_COPPER_MOVE(REG_LAYER_2_RAM_BANK, PAGE_WORLD / 2);
    copper_list[9] = SP_COPPER_MOVE(REG_LAYER_2_OFFSET_X, (uint8_t)(cam_px - 16));
    copper_list[10] = SP_COPPER_MOVE(REG_LAYER_2_OFFSET_Y, sy);
    copper_list[11] = SP_COPPER_MOVE(REG_CLIP_WINDOW_CONTROL, 0x01);
    copper_list[12] = SP_COPPER_MOVE(REG_CLIP_WINDOW_LAYER_2, curtain << 1);
    copper_list[13] = SP_COPPER_MOVE(REG_CLIP_WINDOW_LAYER_2, 255 - (curtain << 1));
}

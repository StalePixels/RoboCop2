/* Drawing on the one screen of bank front. */
#include <arch/zxn.h>
#include <z80.h>
#include <string.h>

#include "copper/copper.h"
#include "mem/mem.h"
#include "spooge.h"
#include "front.h"

#define DRAW        0x2000U             /* slot 1: the page of Layer 2 */
#define READ        0x0000U             /* slot 0: a page of the original */

uint8_t draw_page = PAGE_WORLD;

static uint8_t *at(uint8_t x, uint8_t y)
{
    sp_mmu_slot_map(1, draw_page + (y >> 5));
    return (uint8_t *)(DRAW + ((uint16_t)(y & 31) << 8) + x);
}

uint8_t peek(uint8_t page, uint16_t from)
{
    sp_mmu_slot_map(0, page + (uint8_t)(from >> 13));
    return *(const uint8_t *)(READ + (from & 0x1FFF));
}

void box(uint8_t x, uint8_t y, uint8_t w, uint8_t h, uint8_t colour)
{
    uint16_t n = w ? w : 256;

    for (; h; --h, ++y)
        memset(at(x, y), colour, n);
}

void screen_open(void)
{
    uint8_t i;

    draw_page = PAGE_WORLD;
    sp_copper_mode(SP_COPPER_STOP);
    ZXN_NEXTREG(REG_SPRITE_LAYER_SYSTEM, 0x40);
    ZXN_NEXTREG(REG_LAYER_2_RAM_BANK, BANK_WORLD);
    ZXN_NEXTREG(REG_LAYER_2_OFFSET_X, 0);
    ZXN_NEXTREG(REG_LAYER_2_OFFSET_Y, 0);
    for (i = 0; i != 6; ++i) {
        sp_mmu_slot_map(1, PAGE_WORLD + i);
        memset((void *)DRAW, 0, 0x2000);
    }
    /* each index is its own colour here */
    ZXN_NEXTREG(REG_PALETTE_CONTROL, 0x10);
    ZXN_NEXTREG(REG_PALETTE_INDEX, 0);
    i = 0;
    do {
        ZXN_NEXTREGA(REG_PALETTE_VALUE_8, i);
    } while (++i);
    ZXN_NEXTREG(REG_PALETTE_CONTROL, 0x00);
    sp_mmu_slot_map(2, 48);
    sp_mmu_slot_map(3, 49);
    z80_outp(0x123B, 0x02);
}

uint8_t zx_colour(uint8_t attribute, uint8_t set)
{
    uint8_t c = set ? attribute & 7 : (attribute >> 3) & 7, v = 0;

    if (attribute & 0x40) {
        if (c & 1)
            v |= 0x03;
        if (c & 2)
            v |= 0xE0;
        if (c & 4)
            v |= 0x1C;
    } else {
        if (c & 1)
            v |= 0x02;
        if (c & 2)
            v |= 0xA0;
        if (c & 4)
            v |= 0x14;
    }
    return v == PIC_TRANSPARENT ? 0xC3 : v;      /* bright magenta is the transparent colour */
}

void eight_pixels(uint8_t x, uint8_t y, uint8_t b, uint8_t ink, uint8_t paper)
{
    uint8_t *to = at(x, y);
    uint8_t i;

    for (i = 8; i; --i, ++to, b <<= 1)
        *to = (b & 0x80) ? ink : paper;
}

void picture(uint8_t x, uint8_t y, uint8_t w, uint8_t h, uint8_t page, uint16_t from, uint8_t attribute)
{
    uint8_t ink = zx_colour(attribute, 1), paper = zx_colour(attribute, 0), c;

    for (; h; --h, ++y)
        for (c = 0; c != w; ++c, ++from)
            eight_pixels(x + 8 * c, y, peek(page, from), ink, paper);
}

void attributes(uint8_t page, uint16_t from, uint8_t cells, uint8_t rows, uint8_t *to)
{
    uint16_t n;

    for (n = (uint16_t)cells * rows; n; --n)
        *to++ = peek(page, from++);
}

void picture_in(uint8_t x, uint8_t y, uint8_t w, uint8_t h, uint8_t page, uint16_t from, const uint8_t *with)
{
    uint8_t r, c, a;

    for (r = 0; r != h; ++r)
        for (c = 0; c != w; ++c, ++from) {
            a = with[(uint16_t)(r >> 3) * w + c];
            eight_pixels(x + 8 * c, y + r, peek(page, from), zx_colour(a, 1), zx_colour(a, 0));
        }
}

void finished(uint8_t x, uint8_t y, uint16_t n)
{
    pic_t pic;
    uint16_t from;
    uint8_t r;

    pic_get(n, &pic);
    from = pic.off;
    for (r = 0; r != (uint8_t)pic.h; ++r, ++y) {
        if (from >= 0x2000) {           /* a row never lies in two pages */
            from -= 0x2000;
            ++pic.page;
        }
        sp_mmu_slot_map(0, pic.page);
        memcpy(at(x, y), (const void *)(READ + from), pic.w);
        from += pic.w;
    }
}

void wait_frames(uint8_t n)
{
    uint8_t from = frames;

    while ((uint8_t)(frames - from) < n)
        ;
}

uint8_t fire_or_wait(uint8_t n)
{
    uint8_t from = frames;

    while ((uint8_t)(frames - from) < n)
        if (keys_now() & K_FIRE)
            return 1;
    return 0;
}

void wait_no_key(void)
{
    while ((z80_inp(0x00FE) & 0x1F) != 0x1F || (keys_now() & K_FIRE))
        ;
}

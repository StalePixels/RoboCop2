/* The shooting range on the screen: a street of 16 x 8 tiles, targets in front of it, and
 * cross lines that aim. All pictures are in the original's bank 3. */
#include <arch/zxn.h>
#include <string.h>

#include "mem/mem.h"
#include "spooge.h"
#include "front.h"

#define ORIG_3      56
#define OF(a)       ((a) - 0xC000U)
#define MAP         OF(0xE7E4)          /* the lowest row comes first */
#define TILES       OF(0xDFC4)
#define COLOURS     OF(0xFD4B)          /* 32 x 16 attributes */
#define ORDER_AT    OF(0xF2AC)
#define SIZES       OF(0xF254)
#define RESULT      0x0000

#define PASS_FRAMES 3
#define HEIGHT      128

/* The street is drawn once on a screen of its own. Two more screens take turns: one is shown, and on
 * the other the street comes back from there where something was in front of it. */
#define PAGE_STREET 108                 /* Layer 2 bank 54, the panel's: it is drawn again later */

static uint8_t from_street(uint8_t x, uint8_t y)
{
    sp_mmu_slot_map(0, PAGE_STREET + (y >> 5));
    return *(const uint8_t *)(((uint16_t)(y & 31) << 8) + x);
}

static void restore(uint8_t x, uint8_t y, uint8_t w, uint8_t h)
{
    for (; h && y < HEIGHT; --h, ++y) {
        from_street(x, y);
        sp_mmu_slot_map(1, draw_page + (y >> 5));
        memcpy((void *)(0x2000U + ((uint16_t)(y & 31) << 8) + x), (const void *)(((uint16_t)(y & 31) << 8) + x), w ? w : 256);
    }
}

/* The first screen, with the panel, to another one. */
static void copy_screen(uint8_t to, uint8_t pages)
{
    uint8_t p;

    for (p = 0; p != pages; ++p) {
        sp_mmu_slot_map(0, PAGE_WORLD + p);
        sp_mmu_slot_map(1, to + p);
        memcpy((void *)0x2000U, (const void *)0x0000U, 0x2000);
    }
}

/* What is in front of the street on each of the two screens. */
typedef struct {
    uint8_t aim_x, aim_y;
    uint8_t box_x, box_y, box_w, box_h, box_on;
    uint8_t label_on;
    uint8_t moved;                      /* tiles of the street that have changed since: M_* */
    target_t target[TARGETS];
} drawn_t;

static drawn_t drawn[2];
static drawn_t *d;                      /* of the screen that is not shown */

#define M_LOW       1
#define M_HIGH      2
#define M_BOARD     4

/* Two columns of pixels, down from y. */
#define STREET      0
#define DARK_LIGHT  1
#define LIGHT_DARK  2

static void two_columns(uint8_t x, uint8_t y, uint8_t h, uint8_t how)
{
    uint8_t *to;
    uint8_t n, left = how == LIGHT_DARK ? 0xFF : 0x00;

    while (h) {
        sp_mmu_slot_map(1, draw_page + (y >> 5));
        if (how == STREET)
            sp_mmu_slot_map(0, PAGE_STREET + (y >> 5));
        to = (uint8_t *)(0x2000U + ((uint16_t)(y & 31) << 8) + x);
        n = 32 - (y & 31);
        if (n > h)
            n = h;
        y += n;
        h -= n;
        if (how == STREET)
            for (; n; --n, to += 256) {
                to[0] = *(to - 0x2000U);
                to[1] = *(to - 0x1FFFU);
            }
        else
            for (; n; --n, to += 256) {
                to[0] = left;
                to[1] = ~left;
            }
    }
}

static void draw_tile(uint8_t r, uint8_t c, uint8_t t)
{
    uint16_t from = TILES + 32 * (uint16_t)t;
    uint8_t k, h, a;

    for (k = 0; k != 16; ++k)
        for (h = 0; h != 2; ++h, ++from) {
            a = peek(ORIG_3, COLOURS + 32 * (uint16_t)(2 * r + (k >> 3)) + 2 * c + h);
            eight_pixels(16 * c + 8 * h, 16 * r + k, peek(ORIG_3, from), zx_colour(a, 1), zx_colour(a, 0));
        }
}

static void draw_street(void)
{
    uint8_t r, c;

    for (r = 0; r != 8; ++r)
        for (c = 0; c != 16; ++c)
            draw_tile(r, c, peek(ORIG_3, MAP + 16 * (uint16_t)(7 - r) + c));
}

/* The targets keep the colours of the street behind them, as in the original. */
static void draw_target(const target_t *t)
{
    const uint8_t *size = range_sizes + 4 * t->kind;
    uint16_t from = OF(size[0] | (uint16_t)size[1] << 8);
    uint8_t h = size[2], w = size[3], r, c, y = t->y, x, a, keep, b, i, ink, paper;
    uint8_t *to;

    for (r = 0; r != h; ++r, --y) {
        x = (uint8_t)(t->x + ((t->kind & 1) && t->kind < 16 ? t->to_side : 0)) << 3;
        for (c = 0; c != w; ++c, x += 8) {
            keep = 0;
            if (t->kind >= 16)
                keep = peek(ORIG_3, from++);
            b = peek(ORIG_3, from++);
            if (y >= HEIGHT)
                continue;
            a = peek(ORIG_3, COLOURS + 32 * (uint16_t)(y >> 3) + (x >> 3));
            ink = zx_colour(a, 1);
            paper = zx_colour(a, 0);
            sp_mmu_slot_map(1, draw_page + (y >> 5));
            to = (uint8_t *)(0x2000U + ((uint16_t)(y & 31) << 8) + x);
            for (i = 0x80; i; i >>= 1, ++to)
                if (b & i)
                    *to = ink;
                else if (!(keep & i))
                    *to = paper;
        }
    }
}

static void area_of(const target_t *t)
{
    const uint8_t *size;

    if (t->kind == NONE)
        return;
    size = range_sizes + 4 * t->kind;
    restore((uint8_t)(t->x + ((t->kind & 1) && t->kind < 16 ? t->to_side : 0)) << 3, t->y - size[2] + 1, size[3] << 3, size[2]);
}

static void draw_aim(void)
{
    d->aim_x = (range.x << 3) + 3;
    d->aim_y = range.y;
    box(0, range.y, 0, 1, 0xFF);
    box(0, range.y + 1, 0, 1, 0x00);
    two_columns(d->aim_x, 0, HEIGHT, DARK_LIGHT);
}

/* The box of a shot closes in on the aim. An edge outside the street is not drawn. */
#define NO_TOP      1
#define NO_BOTTOM   2
#define NO_LEFT     4
#define NO_RIGHT    8

static void draw_box(void)
{
    int16_t v;
    uint8_t box_x, box_y, box_w, box_h, box_edges;

    if (!range.shot)
        return;
    box_edges = 0;
    box_h = range.shot_y;
    v = (int16_t)range.y - (range.shot_y >> 1);
    if (v < 0) {
        box_h += v;
        box_edges |= NO_TOP;
        v = 0;
    }
    box_y = (uint8_t)v;
    if (box_y + box_h >= HEIGHT) {
        box_h = HEIGHT - box_y;
        box_edges |= NO_BOTTOM;
    }
    box_w = range.shot_x;
    v = (int16_t)range.x - (range.shot_x >> 1);
    if (v < 0) {
        box_w += v;
        box_edges |= NO_LEFT;
        v = 0;
    }
    box_x = (uint8_t)v << 3;
    if ((uint8_t)v + box_w >= 32) {
        box_w = 32 - (uint8_t)v;
        box_edges |= NO_RIGHT;
    }
    box_w <<= 3;
    if (!box_h || !box_w)
        return;
    d->box_on = 1;
    d->box_x = box_x;
    d->box_y = box_y;
    d->box_w = box_w;
    d->box_h = box_h;
    if (!(box_edges & NO_TOP)) {
        box(box_x, box_y, box_w, 1, 0xFF);
        box(box_x, box_y + 1, box_w, 1, 0x00);
    }
    if (!(box_edges & NO_BOTTOM)) {
        box(box_x, box_y + box_h - 1, box_w, 1, 0xFF);
        box(box_x, box_y + box_h - 2, box_w, 1, 0x00);
    }
    if (!(box_edges & NO_RIGHT))
        two_columns(box_x + box_w - 2, box_y, box_h, DARK_LIGHT);
    if (!(box_edges & NO_LEFT))
        two_columns(box_x, box_y, box_h, LIGHT_DARK);
}

/* The label at the lower left, while no shot is under way: on for 4 passes, off for 4. */
#define LABEL       OF(0xF491)          /* 8 rows of 8 pairs: AND, OR */
#define LABEL_Y     116

static uint8_t passes;

static void draw_label(void)
{
    uint8_t r, c, i, keep, b, paper = zx_colour(peek(ORIG_3, COLOURS + 32 * 14 + 1), 0);
    uint8_t ink = zx_colour(peek(ORIG_3, COLOURS + 32 * 14 + 1), 1);
    uint16_t from = LABEL;
    uint8_t *to;

    if ((passes & 4) || range.shot)
        return;
    d->label_on = 1;
    for (r = 0; r != 8; ++r)
        for (c = 0; c != 8; ++c, from += 2) {
            keep = peek(ORIG_3, from);
            b = peek(ORIG_3, from + 1);
            sp_mmu_slot_map(1, draw_page + ((LABEL_Y + r) >> 5));
            to = (uint8_t *)(0x2000U + ((uint16_t)((LABEL_Y + r) & 31) << 8) + 8 + 8 * c);
            for (i = 0x80; i; i >>= 1, ++to)
                if (b & i)
                    *to = ink;
                else if (!(keep & i))
                    *to = paper;
        }
}

/* Three places of the street move: the board on the roof turns, and two lamps of the hotel. */
#define LAMP_LOW    (16 * 3 + 8)
#define LAMP_HIGH   (16 * 2 + 8)
#define BOARD       13

static uint8_t low, high, board;        /* their tiles */
static uint8_t low_moves, thirds;

/* The street's own screen gets the new tile, and the other two take it from there. */
static void change_tile(uint8_t cell, uint8_t t)
{
    uint8_t page = draw_page;

    draw_page = PAGE_STREET;
    draw_tile(cell >> 4, cell & 15, t);
    draw_page = page;
}

static void moved(uint8_t what)
{
    drawn_t *p = drawn;

    p->moved |= what;
    ++p;
    p->moved |= what;
}

/* The street again, where something was in front of it, or where it has moved. */
static void undraw(void)
{
    target_t *t = d->target;
    uint8_t i;

    restore(0, d->aim_y, 0, 2);
    two_columns(d->aim_x, 0, HEIGHT, STREET);
    if (d->box_on) {
        restore(d->box_x, d->box_y, d->box_w, 2);
        restore(d->box_x, d->box_y + d->box_h - 2, d->box_w, 2);
        two_columns(d->box_x, d->box_y, d->box_h, STREET);
        two_columns(d->box_x + d->box_w - 2, d->box_y, d->box_h, STREET);
        d->box_on = 0;
    }
    if (d->label_on)
        restore(8, LABEL_Y, 64, 8);
    d->label_on = 0;
    if (d->moved & M_LOW)
        restore((LAMP_LOW & 15) << 4, LAMP_LOW & 0xF0, 16, 16);
    if (d->moved & M_HIGH)
        restore((LAMP_HIGH & 15) << 4, LAMP_HIGH & 0xF0, 16, 16);
    if (d->moved & M_BOARD)
        restore((BOARD & 15) << 4, BOARD & 0xF0, 32, 16);
    d->moved = 0;
    for (i = 0; i != TARGETS; ++i, ++t)
        area_of(t);
}

static void street_moves(void)
{
    if (!(passes & 3)) {
        if (chance(R_PLACE) & 1) {
            high ^= 3;
            change_tile(LAMP_HIGH, high);
            moved(M_HIGH);
        }
        if (low_moves) {
            if (++low == 0x0F) {
                low = 0x0B;
                low_moves = 0;
            }
            change_tile(LAMP_LOW, low);
            moved(M_LOW);
        }
    }
    if (!low_moves && (chance(R_PLACE) & 0x7F) < 3)
        low_moves = 1;
    if (++thirds == 3) {
        thirds = 0;
        board = board == 0x3F ? 0x39 : board + 2;
        change_tile(BOARD, board);
        change_tile(BOARD + 1, board + 1);
        moved(M_BOARD);
    }
}

/* A line of the result, with its number. */
static void result(uint8_t x, uint8_t y, uint8_t colour, uint16_t v)
{
    wait_frames(40);
    text_x = x;
    text_y = y;
    text_colour = colour;
    text_number(v, 3);
}

#define PAGE_3_AT   2                   /* bank 3 in slots 2 and 3 for its texts: C000 is 4000 */
#define TEXT_3(a)   ((const uint8_t *)((a) - 0x8000U))

static void show_result(void)
{
    uint8_t r = range_rating(), n = 0, left = r;
    const uint8_t *words = TEXT_3(0xF831);     /* 10 letters for each 17 points */

    heading();
    sp_mmu_slot_map(2, ORIG_3);
    sp_mmu_slot_map(3, ORIG_3 + 1);
    /* the font is in bank 5: the printer needs it, so the texts go through `scratch` */
    memcpy(scratch, TEXT_3(0xF7A8), 0x89);
    scratch[0x89] = 0xFF;
    for (; left >= 17; left -= 17)
        ++n;
    memcpy(scratch + 0x90, words + 10 * (uint16_t)n, 10);
    scratch[0x9A] = 0xFF;
    sp_mmu_slot_map(2, 48);
    sp_mmu_slot_map(3, 49);
    text_tall = 1;
    text_at(0, 8, scratch);
    result(144, 0x30, 0x45, range.shots);
    result(192, 0x40, 0x46, range.enemies);
    result(216, 0x50, 0x44, range.civilians);
    result(104, 0x60, 0x43, r);
    text_char('%');
    text_colour = 0x41;
    text_at(0x0E, 0x70, scratch + 0x90);
    weak_aim = r < 50;
    fire_or_wait(255);
    fire_or_wait(255);
}

/* Plays the shooting range of stage 2 or 5. */
void *range_play(void)
{
    uint8_t seen, i;

    clock_open();
    panel_screen();
    for (i = 0; i != 88; ++i)
        range_sizes_here[i] = peek(ORIG_3, SIZES + i);
    range_sizes = range_sizes_here;
    for (i = 0; i != 208; ++i)
        range_order_here[i] = peek(ORIG_3, ORDER_AT + i);
    range_order = range_order_here;
    draw_street();
    copy_screen(PAGE_STREET, 4);
    copy_screen(PAGE_SECOND, 6);
    panel_twin();
    high = 0x09;
    low = 0x0B;
    board = 0x39;
    low_moves = thirds = passes = 0;
    range_begin(chance(R_PLACE) & 31);
    range.shot_x = 13;
    range.shot_y = 0x68;
    memset(drawn, 0, sizeof drawn);
    for (d = drawn, i = 0; i != TARGETS; ++i)
        d->target[i].kind = NONE;
    memcpy(d + 1, d, sizeof *d);
    draw_page = PAGE_SECOND;
    seen = frames;
    while (!play.time_up) {
        ++passes;
        d = drawn;
        if (draw_page == PAGE_SECOND)
            ++d;
        street_moves();
        undraw();
        for (i = 0; i != TARGETS; ++i)
            if (range.target[i].kind != NONE)
                draw_target(range.target + i);
        memcpy(d->target, range.target, sizeof d->target);
        draw_label();
        draw_aim();
        draw_box();
        panel_values();
        sound_wanted = NO_SOUND;
        range_pass(keys_now());
        if (sound_wanted != NO_SOUND)
            ask_effect = sound_wanted;
        clock_pass();
        while ((uint8_t)(frames - seen) < PASS_FRAMES)
            ;
        seen = frames;
        ZXN_NEXTREGA(REG_LAYER_2_RAM_BANK, draw_page >> 1);
        draw_page = draw_page == PAGE_SECOND ? PAGE_WORLD : PAGE_SECOND;
    }
    draw_page = PAGE_WORLD;
    box(0, 0, 0, 128, 0);
    panel_values();
    ZXN_NEXTREG(REG_LAYER_2_RAM_BANK, BANK_WORLD);
    show_result();
    outcome = 1;
    return 0;
}

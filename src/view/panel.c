/* The panel below the play area, the borders at its sides, and the energy bar.
 * The places are those of the original (docs/map.md, "The panel"). */
#include <arch/zxn.h>
#include <z80.h>
#include <string.h>

#include "mem/mem.h"
#include "spooge.h"
#include "view.h"

/* page PAGE_HUD, in slot 3 */
#define FONT        DATA_AT                 /* 59 letters from the space on, 8 bytes each */
#define HEAD        (DATA_AT + 0x200)       /* a life, 16 x 15 */
#define SIDES       (DATA_AT + 0x220)       /* the left and the right border, 16 x 16 */
#define FRAME       (DATA_AT + 0x260)       /* the energy bar: 14 rows of 6 pairs, the last first */

#define LIGHTS      (DATA_AT + 0x310)       /* 5 pictures of 8 rows of AND, OR, the last row first */
#define L_HOSTAGE   (DATA_AT + 0x360)       /* labels: 8 rows of 6 pairs, the last row first */
#define L_WARM      (DATA_AT + 0x3C0)

#define ORIG_5      48
#define ORIG_2      50
#define ORIG_0      52

#define P_LEFT      123                     /* their places in pattern RAM */
#define P_RIGHT     124
#define P_BAR       125
#define P_LIGHT     118                     /* two lights, the same picture */
#define P_LABEL     119                     /* 3 places */

static void copy(uint8_t page, uint16_t from, uint16_t to, uint8_t n)
{
    uint8_t v;

    page += (uint8_t)(from >> 13);
    from &= 0x1FFF;
    while (n) {
        sp_mmu_slot_map(3, page);
        v = *(const uint8_t *)(DATA_AT + from);
        sp_mmu_slot_map(3, PAGE_HUD);
        *(uint8_t *)to = v;
        ++to;
        --n;
        if (++from == 0x2000) {
            from = 0;
            ++page;
        }
    }
}

/* A row of 8 pixels, one byte for each. */
static void row_put(uint8_t *to, uint8_t bits, uint8_t ink)
{
    uint8_t i;

    for (i = 8; i; --i, ++to, bits <<= 1)
        *to = (bits & 0x80) ? ink : 0x00;
}

static uint8_t letters;                 /* the colour of letter() */

static uint8_t *panel_at(uint8_t x, uint8_t y)
{
    sp_mmu_slot_map(1, PAGE_PANEL + (y >> 5));
    return (uint8_t *)(DRAW_AT + ((uint16_t)(y & 31) << 8) + x);
}

/* A letter of the original's font. tall: each row twice. */
static void letter(uint8_t x, uint8_t y, uint8_t c, uint8_t tall)
{
    const uint8_t *from = (const uint8_t *)(FONT + 8 * (uint16_t)(c - ' '));
    uint8_t r;

    for (r = 0; r != 7; ++r, ++from) {
        row_put(panel_at(x, y++), *from, letters);
        if (tall)
            row_put(panel_at(x, y++), *from, letters);
    }
}

static void two_digits(uint8_t x, uint8_t y, uint8_t bcd)
{
    letter(x, y, '0' + (bcd >> 4), 0);
    letter(x + 8, y, '0' + (bcd & 15), 0);
}

static void draw_lives(uint8_t n)
{
    const uint8_t *from;
    uint8_t i, r;

    if (n > 3)
        n = 3;
    for (i = 0; i != 3; ++i) {
        from = (const uint8_t *)HEAD;
        for (r = 0; r != 15; ++r, from += 2) {
            row_put(panel_at(176 + 16 * i, 136 + r), i < n ? from[0] : 0, r < 8 ? 0x5F : 0x36);
            row_put(panel_at(184 + 16 * i, 136 + r), i < n ? from[1] : 0, r < 8 ? 0x5F : 0x36);
        }
    }
}

static void pattern_begin(uint8_t n)
{
    z80_outp(0x303B, (n >> 1) | ((n & 1) ? 0x80 : 0));
}

/* 8 pixels with 4 bits each: `on` for a set bit, `off` for a clear one, and 3 (transparent)
 * where `keep` has a set bit and nothing is drawn. */
static void pattern_row(uint8_t bits, uint8_t keep, uint8_t on, uint8_t off)
{
    uint8_t i, v;

    for (i = 4; i; --i, bits <<= 2, keep <<= 2) {
        v = (bits & 0x80) ? on : (keep & 0x80) ? 3 : off;
        v <<= 4;
        v |= (bits & 0x40) ? on : (keep & 0x40) ? 3 : off;
        z80_outp(0x5B, v);
    }
}

static void send_side(uint8_t place, uint16_t from)
{
    const uint8_t *p = (const uint8_t *)from;
    uint8_t i;

    pattern_begin(place);
    for (i = 32; i; --i, ++p)
        pattern_row(*p, 0, 15, 0);
}

/* The bar: a frame of 48 x 14, and in it 32 x 6 pixels for 32 points in four colours. */
static void send_bar(uint8_t points)
{
    uint8_t tile, r, c, full, bits, colour;
    const uint8_t *p;

    for (tile = 0; tile != 3; ++tile) {
        pattern_begin(P_BAR + tile);
        for (r = 0; r != 16; ++r)
            for (c = 2 * tile; c != 2 * tile + 2; ++c) {
                if (r > 13) {
                    pattern_row(0, 0xFF, 0, 0);
                    continue;
                }
                p = (const uint8_t *)(FRAME + 12 * (uint16_t)(13 - r) + 2 * c);
                if (r < 4 || r >= 10 || !c || c == 5) {
                    pattern_row(p[1], p[0], 15, 0);
                    continue;
                }
                full = 8 * (c - 1);
                bits = points <= full ? 0 : points >= full + 8 ? 0xFF : (uint8_t)(0xFF << (8 - (points - full)));
                colour = c == 1 ? 1 : c == 2 ? 2 : c == 3 ? 4 : 5;
                pattern_row(bits, 0, colour, 0);
            }
    }
}

/* The lights change on every second pass, and the label between them blinks. */
static void send_light(uint8_t n)
{
    const uint8_t *p = (const uint8_t *)(LIGHTS + 16 * (uint16_t)n + 14);
    uint8_t r;

    pattern_begin(P_LIGHT);
    for (r = 0; r != 16; ++r) {
        if (r < 8) {
            pattern_row(p[1], p[0], 15, 0);
            p -= 2;
        } else
            pattern_row(0, 0xFF, 0, 0);
        pattern_row(0, 0xFF, 0, 0);
    }
}

static void send_label(uint16_t from)
{
    const uint8_t *p;
    uint8_t tile, r, c;

    for (tile = 0; tile != 3; ++tile) {
        pattern_begin(P_LABEL + tile);
        for (r = 0; r != 16; ++r)
            for (c = 2 * tile; c != 2 * tile + 2; ++c) {
                p = (const uint8_t *)(from + 12 * (uint16_t)(7 - (r & 7)) + 2 * c);
                if (r < 8)
                    pattern_row(p[1], p[0], 15, 0);
                else
                    pattern_row(0, 0xFF, 0, 0);
            }
    }
}

static void fixed_sprite(uint8_t *at, uint8_t x, uint8_t y, uint8_t place, uint8_t colours)
{
    uint16_t sx = (uint16_t)x + 32;

    at[0] = (uint8_t)sx;
    at[1] = y + 32;
    at[2] = colours | (uint8_t)(sx >> 8);
    at[3] = 0xC0 | (place >> 1);
    at[4] = 0x80 | ((place & 1) ? 0x40 : 0);
}

static void colour(uint8_t n, uint8_t rgb)
{
    ZXN_NEXTREGA(REG_PALETTE_INDEX, n);
    ZXN_NEXTREGA(REG_PALETTE_VALUE_8, rgb);
}

void panel_open(void)
{
    pic_t pic;
    uint8_t i;

    pic_get(PIC_PANEL_PANEL, &pic);
    for (i = 0; i != 2; ++i) {
        sp_mmu_slot_map(3, pic.page + i);
        sp_mmu_slot_map(1, PAGE_PANEL + 4 + i);
        memcpy((void *)DRAW_AT, (const void *)DATA_AT, 0x2000);
    }
    copy(ORIG_5, 0x1E00, FONT, 236);
    copy(ORIG_5, 0x1E00 + 236, FONT + 236, 236);
    copy(ORIG_5, 0x1B71, HEAD, 30);
    copy(ORIG_5, 0x1CA0, SIDES, 64);
    copy(ORIG_0, 0x0A00 + (0xFE2A - 0xF780), FRAME, 168);
    copy(ORIG_2, 0x1908, LIGHTS, 80);
    copy(ORIG_2, 0x1A6A, L_HOSTAGE, 96);
    copy(ORIG_2, 0x1958, L_WARM, 96);

    /* colours of the sprites: 16 on for the bar, 32 on for the borders */
    ZXN_NEXTREG(REG_PALETTE_CONTROL, 0x20);
    colour(16, 0x00);
    colour(17, 0xE0);
    colour(18, 0xB4);
    colour(20, 0xFC);
    colour(21, 0xB6);
    colour(31, 0xFF);
    colour(32, 0x00);
    colour(47, 0x03);
    ZXN_NEXTREG(REG_PALETTE_CONTROL, 0x00);

    sp_mmu_slot_map(3, PAGE_HUD);
    send_side(P_LEFT, SIDES);
    send_side(P_RIGHT, SIDES + 32);
    for (i = 0; i != 8; ++i) {
        fixed_sprite(attr[2 * i], 0, 16 * i, P_LEFT, 0x20);
        fixed_sprite(attr[2 * i + 1], 240, 16 * i, P_RIGHT, 0x20);
    }
    for (i = 0; i != 3; ++i)
        fixed_sprite(attr[16 + i], 176 + 16 * i, 5, P_BAR + i, 0x10);
    memset(had_clock, 0xFF, sizeof had_clock);
    memset(had_score, 0xAA, sizeof had_score);
    had_lives = had_energy = had_arrests = 0xFF;
    had_ammo[0] = had_ammo[1] = 0xAA;
    fixed_sprite(attr[19], 24, 7, P_LIGHT, 0x10);
    fixed_sprite(attr[20], 96, 7, P_LIGHT, 0x10);
    for (i = 0; i != 3; ++i)
        fixed_sprite(attr[21 + i], 40 + 16 * i, 7, P_LABEL + i, 0x10);
    had_light = had_label = 0xFF;
}

/* 1 when a value is not the one on the screen, which is then taken over.
 * WORKAROUND(z88dk array-same-index-one-read): plain is `had_score[i] != score[i]` in the loops of
 * panel_draw. zsdcc drops one of the two reads there, and compares a value with itself. */
static uint8_t changed(uint8_t *had, uint8_t v)
{
    if (*had == v)
        return 0;
    *had = v;
    return 1;
}

/* What has changed, after line 128. */
void panel_draw(void)
{
    uint8_t i, v;

    sp_mmu_slot_map(3, PAGE_HUD);
    /* in the last minute the time blinks, red and black */
    letters = play.clock[0] != '0' ? 0xF8 : (flicker & 1) ? 0xA0 : 0x00;
    if (changed(&had_clock_colour, letters))
        memset(had_clock, 0xFF, sizeof had_clock);
    for (i = 0; i != 3; ++i) {
        v = play.clock[i];
        if (changed(had_clock + i, v))
            letter(i ? 120 + 8 * i : 112, 144, v, 1);
    }
    letters = 0xFF;
    for (i = 0; i != 4; ++i) {
        v = score[i];
        if (changed(had_score + i, v))
            two_digits(168 + 16 * i, 160, v);
    }
    for (i = 0; i != 2; ++i) {
        v = ammo[1 + 2 * i];
        if (changed(had_ammo + i, v))
            two_digits(40 + 24 * i, 145, v);
    }
    if (changed(&had_arrests, arrests))
        two_digits(40, 160, arrests);
    if (changed(&had_lives, lives))
        draw_lives(lives);
    v = flicker % 10 >> 1;
    if (changed(&had_light, v))
        send_light(v);
    v = arrest ? 1 : warm ? 2 : 0;
    if (changed(&had_label, v) && v)
        send_label(v == 1 ? L_HOSTAGE : L_WARM);
    v = (v && (flicker & 4)) ? 0xC0 : 0x40;
    for (i = 21; i != 24; ++i)
        attr[i][3] = v | ((P_LABEL + i - 21) >> 1);
    v = (energy & 0x80) ? 0 : energy;
    if (changed(&had_energy, v))
        send_bar(v);
}

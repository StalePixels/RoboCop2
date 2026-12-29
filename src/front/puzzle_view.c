/* The puzzle on the screen. All pictures are in the original's bank 3. */
#include <string.h>

#include "front.h"

#define ORIG_3      56                  /* its first page */
#define OF(a)       ((a) - 0xC000U)

#define TILES       OF(0xC000)          /* 16 x 16, 32 bytes: a cell's value is its tile */
#define CURSOR      OF(0xDF1C)          /* 16 rows of two pairs: AND, OR */
#define FRAME       OF(0xD29C)          /* the frame of the picture at the right */
#define FACE_1      OF(0xCE9C)          /* 64 x 64: whom he remembers */
#define FACE_2      OF(0xD09C)
#define ORDER_OF_GOALS OF(0xD859)
#define SAY_BEGIN   OF(0xDAB7)
#define SAY_AGAIN   OF(0xDA97)
#define ROUNDS      OF(0xCE7C)          /* 8 pointers, then 8 x goals, time */

#define LAMPS       OF(0xD947)          /* the attribute of a lamp for each round */

#define PASS_FRAMES 2

static uint8_t scan;
static uint8_t blink, dark, hue;        /* passes since the last blink, and its state */
static uint8_t lamp_colour, lamp_up;
static uint8_t found_n, found_before;

static uint16_t word(uint16_t from)
{
    return peek(ORIG_3, from) | (uint16_t)peek(ORIG_3, from + 1) << 8;
}

static void draw_cell(uint8_t i)
{
    uint8_t c = puzzle.cell[i], x = (i % FIELD_W) << 4, y = (i / FIELD_W) << 4, r;
    uint16_t from = TILES + 32 * (uint16_t)c;
    uint8_t ink = zx_colour(c == CELL_GOAL ? 0x46 : c == CELL_TRAP ? (dark ? 0x02 : 0x42) : 0x04, 1);

    for (r = 0; r != 16; ++r, from += 2) {
        eight_pixels(x, y + r, peek(ORIG_3, from), ink, 0);
        eight_pixels(x + 8, y + r, peek(ORIG_3, from + 1), ink, 0);
    }
    shown[i] = c;
}

static void draw_cursor(void)
{
    uint8_t x = puzzle.x << 4, y = puzzle.y << 4, r, k, b;
    uint16_t cell = TILES + 32 * (uint16_t)puzzle.cell[puzzle.y * FIELD_W + puzzle.x], from = CURSOR;
    uint8_t ink = zx_colour(0x45, 1);

    for (r = 0; r != 16; ++r)
        for (k = 0; k != 2; ++k, from += 2, ++cell) {
            b = peek(ORIG_3, cell) & peek(ORIG_3, from);
            eight_pixels(x + 8 * k, y + r, b | peek(ORIG_3, from + 1), ink, 0);
        }
    shown[puzzle.y * FIELD_W + puzzle.x] = 0xFF;
}

static void draw_field(void)
{
    const uint8_t *cell = puzzle.cell;
    const uint8_t *had = shown;
    uint8_t i, c, here = puzzle.y * FIELD_W + puzzle.x;

    /* WORKAROUND(z88dk array-same-index-one-read): plain is `shown[i] != puzzle.cell[i]`. zsdcc can
     * drop one of the two reads, and compare a value with itself. */
    for (i = 0; i != FIELD; ++i, ++cell, ++had) {
        c = *cell;
        if (*had != c && i != here)     /* draw_cursor draws all of that cell */
            draw_cell(i);
    }
    draw_cursor();
}

static void draw_frame(void)
{
    picture(176, 0, 10, 8, ORIG_3, FRAME, 0x45);
    picture(176, 8, 1, 64, ORIG_3, FRAME + 80, 0x45);
    picture(248, 8, 1, 64, ORIG_3, FRAME + 144, 0x45);
    picture(176, 72, 10, 8, ORIG_3, FRAME + 208, 0x45);
    attributes(ORIG_3, FRAME + 768, 10, 6, scratch);
    picture_in(176, 80, 10, 48, ORIG_3, FRAME + 288, scratch);
}

/* One row of the face for each pass, where he remembers it, then a row of noise, and a line that
 * runs down in front of them. The places turn by 7 bits with each row. */
static uint8_t mask[8];

static void scan_face(void)
{
    uint16_t from;
    uint8_t *m = mask;
    uint8_t c, first, v, ink = zx_colour(0x47, 1);

    scan = (scan + 1) & 63;
    if (!scan)
        memcpy(mask, found, sizeof mask);
    from = (stage_n == 1 ? FACE_1 : FACE_2) + 8 * (uint16_t)scan;
    for (c = 0; c != 8; ++c, ++m) {
        eight_pixels(184 + 8 * c, 8 + scan, peek(ORIG_3, from + c) & *m, ink, 0);
        eight_pixels(184 + 8 * c, 8 + ((scan + 1) & 63), chance(R_PLACE), ink, 0);
    }
    box(184, 8 + ((scan + 2) & 63), 64, 1, ink);
    m = mask;
    first = *m;
    for (c = 7; c; --c, ++m) {
        v = (uint8_t)(*m << 7);
        v |= m[1] >> 1;
        *m = v;
    }
    v = (uint8_t)(*m << 7);
    v |= first >> 1;
    *m = v;
}

/* Each goal gives two columns of the face, in the original's order. All 32 goals give it all. */
static void find_places(void)
{
    uint8_t i, v;

    memset(found, 0, sizeof found);
    for (i = 0; i != found_n; ++i) {
        v = peek(ORIG_3, ORDER_OF_GOALS + i);
        found[v >> 3] |= (uint8_t)(1 << (v & 7));
        found[(v >> 3) + 4] |= (uint8_t)(1 << (v & 7));
    }
}

/* A cell of the frame, below its picture, in the colours a. */
static void lamp(uint8_t column, uint8_t row, uint8_t a)
{
    uint16_t from = FRAME + 208 + 80 * (uint16_t)(row - 9) + (column - 22);
    uint8_t k;

    for (k = 0; k != 8; ++k, from += 10)
        eight_pixels(column << 3, (row << 3) + k, peek(ORIG_3, from), zx_colour(a, 1), zx_colour(a, 0));
}

/* The lamp of this round, and the time, go through the colours. */
static void draw_time(void)
{
    uint16_t at = word(LAMPS + 2 * puzzle.round) - 0x5800U;

    if (lamp_colour == 1)
        lamp_up = 1;
    else if (lamp_colour == 7)
        lamp_up = 0;
    lamp_colour += lamp_up ? 1 : -1;
    lamp((uint8_t)at & 31, (uint8_t)(at >> 5), lamp_colour);
    if (++hue & 1)
        return;
    text_x = 208;
    text_y = 96;
    text_tall = 2;
    text_colour = (hue >> 1) & 7;
    text_bcd(puzzle.time);
}

/* The traps and four lamps blink, faster with less time. */
static void draw_blink(void)
{
    uint8_t i;

    if (++blink < puzzle.time)
        return;
    blink = 0;
    dark ^= 1;
    for (i = 0; i != FIELD; ++i)
        if (shown[i] == CELL_TRAP)
            shown[i] = 0xFF;
    for (i = 24; i != 26; ++i) {
        lamp(i, 15, 6 ^ dark);
        lamp(i + 4, 15, 7 ^ dark);
    }
}

static void say(uint16_t from, uint8_t frames_n, uint8_t last)
{
    uint8_t i;

    /* the text is in bank 3: a copy in main memory for the printer */
    for (i = 0; i != 48; ++i)
        scratch[i] = peek(ORIG_3, from + i);
    scratch[48] = 0xFF;
    if (last)
        scratch[17] = last;             /* the number of the memory bank */
    box(0, 0, 176, 128, 0);
    text_tall = 1;
    text_at(4, 0x30, scratch);
    wait_frames(frames_n);
}

static void begin_round(void)
{
    uint8_t i, r = puzzle.round;
    uint16_t from = OF(word(ROUNDS + 2 * r));

    for (i = 0; i != FIELD; ++i)
        scratch[i] = peek(ORIG_3, from + i);
    puzzle_round(scratch, peek(ORIG_3, ROUNDS + 16 + 2 * r), peek(ORIG_3, ROUNDS + 17 + 2 * r));
    memset(shown, 0xFF, sizeof shown);
    blink = dark = 0;
    say(SAY_BEGIN, 100, 0xB1 + (r & 3));
    box(0, 0, 176, 128, 0);
}

/* Plays the puzzle of stage 1 or 4. The result is in `outcome`. */
void *puzzle_play(void)
{
    uint8_t r = P_GO, seen, got;

    clock_open();
    panel_screen();
    puzzle.round = stage_n == 1 ? 0 : 4;
    puzzle.last = puzzle.round + 3;
    puzzle.held = puzzle.ticks = 0;
    scan = 63;
    lamp_colour = 1;
    memset(mask, 0, sizeof mask);
    found_n = found_before = 0;
    find_places();
    draw_frame();
    begin_round();
    for (;;) {
        seen = frames;
        got = puzzle.got;
        sound_wanted = NO_SOUND;
        r = puzzle_pass(keys_now());
        if (sound_wanted != NO_SOUND)
            ask_effect = sound_wanted;
        if (puzzle.got != got || r == P_NEXT || r == P_WON) {
            ++found_n;
            find_places();
        }
        clock_pass();
        if (play.time_up)
            r = P_LOST;
        if (r == P_AGAIN) {
            found_n = found_before;
            find_places();
            say(SAY_AGAIN, 150, 0);
            begin_round();
            continue;
        }
        if (r == P_NEXT) {
            found_before = found_n;
            begin_round();
            continue;
        }
        if (r != P_GO)
            break;
        draw_blink();
        draw_field();
        draw_time();
        /* in the last minute it blinks */
        clock_colour = play.clock[0] != '0' ? 0x46 : (hue & 1) ? 0x02 : 0x00;
        panel_values();
        scan_face();
        while ((uint8_t)(frames - seen) < PASS_FRAMES)
            ;
    }
    if (r == P_WON) {
        memset(found, 0xFF, sizeof found);
        memset(mask, 0xFF, sizeof mask);
        for (seen = 0; seen != 64; ++seen) {
            scan_face();
            wait_frames(1);
        }
        for (seen = 0; seen != 20; ++seen)
            score_add(0x5000);
        ++continues;
        ++lives;
        panel_values();
        wait_frames(200);
    } else
        wait_frames(100);
    outcome = r == P_WON;
    return 0;
}

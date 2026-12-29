/* The messages between the stages, the ends of a game, and the question of a lift. */
#include <string.h>

#include "mem/mem.h"
#include "spooge.h"
#include "front.h"

#define ORIG_2      50

#define T_ORDERS    0x63C3U
#define T_REPORT    0x63F2U
#define T_NO_TIME   0x6448U
#define T_LOST_1    0x604DU             /* the memory is lost, stage 1 and stage 4 */
#define T_LOST_4    0x60F8U
#define T_NO_LIFT   0x6454U
#define T_LOCATE    0x6483U
#define T_WARM      0x6495U
#define T_NUMBER    0x6664U
#define T_RIGHT     0x66B7U
#define T_WRONG     0x66C5U
#define T_OVER      0x6653U
#define T_FIRE      0x5FD8U
#define T_DONE      0x6425U
#define T_STORY     0x618AU
#define REPORTS     0x16DFU             /* in bank 2: a pointer for each stage */
#define ORDERS      0x16EDU

static uint16_t text_of(uint16_t table)
{
    return peek(ORIG_2, table + 2 * stage_n) | (uint16_t)peek(ORIG_2, table + 2 * stage_n + 1) << 8;
}

/* The officer and the badge. */
static void faces(void)
{
    finished(0, 0, PIC_MESSAGE_FACE);
    finished(0, 64, PIC_MESSAGE_BADGE);
}

/* A scene of 256 x 128. Its rows are in the order of the original's buffer. */
static void scene(uint16_t n)
{
    pic_t pic;
    uint8_t y, row;

    pic_get(n, &pic);
    for (y = 0; y != 128; ++y) {
        row = ((y & 15) << 3) + (y >> 4);
        sp_mmu_slot_map(0, pic.page + (row >> 5));
        sp_mmu_slot_map(1, PAGE_WORLD + (y >> 5));
        memcpy((void *)(0x2000U + ((uint16_t)(y & 31) << 8)), (const void *)((uint16_t)(row & 31) << 8), 256);
    }
}

static void wait_tune(void)
{
    wait_frames(5);
    while (tune_plays && !fire_or_wait(1))
        ;
    ask_tune = SILENCE;
}

/* What the player must do in stage_n. */
static void orders(void)
{
    faces();
    text_at(0x0F, 0, TEXT(T_ORDERS));
    text_colour = 0x44;
    text_slow = 2;
    text_go(TEXT(text_of(ORDERS)));
    text_slow = 0;
    fire_or_wait(200);
    scene(PIC_SCENES_START);
    ask_tune = 4;
    wait_tune();
}

static void report(uint8_t late_)
{
    memset(play.clock, '0', sizeof play.clock);
    panel_values();
    box(0, 0, 0, 128, 0);
    faces();
    text_at(0x10, 0, TEXT(T_REPORT));
    text_colour = 0x47;
    text_x = 192;
    text_y = 32;
    text_number(arrests, 2);
    text_x = 192;
    text_y = 24;
    text_tall = 1;
    text_bcd(score[0]);
    text_bcd(score[1]);
    text_bcd(score[2]);
    text_bcd(score[3]);
    text_colour = 0x44;
    text_slow = 2;
    if (late_)
        text_at(0x11, 0x58, TEXT(T_NO_TIME));
    else
        text_at(0x10, 0x48, TEXT(outcome ? text_of(REPORTS) : stage_n == 1 ? T_LOST_1 : T_LOST_4));
    text_slow = 0;
    fire_or_wait(200);
}

/* The end of a stage. The bonus is only for a stage that the player has done. */
static void won(void)
{
    uint8_t i;

    scene(PIC_SCENES_LOST);
    ask_tune = 3;
    wait_tune();
    if (outcome)
        for (i = 0; i != 50; ++i) {
            score_add(0x5000);
            panel_values();
            wait_frames(1);
        }
    report(0);
}

/* 1: the player goes on. Ten digits roll by, from 9 down. */
static uint8_t ask_continue(void)
{
    const uint8_t *from = TEXT(0x5ECF);     /* the font: the last row of the 9 */
    uint8_t d, i, r, ink = zx_colour(0x07, 1);

    if (!continues)
        return 0;
    --continues;
    box(0, 0, 0, 128, 0);
    heading();
    text_at(5, 0x38, TEXT(T_FIRE));
    for (d = 10; d; --d) {
        for (i = 8; i; --i, --from) {
            for (r = 0; r != 14; ++r)
                eight_pixels(120, 0x58 + r, from[r >> 1], ink, 0);
            wait_frames(1);
        }
        if (fire_or_wait(42))
            return 1;
    }
    return 0;
}

static void lost(uint8_t late_)
{
    if (late_)
        report(1);
    scene(PIC_SCENES_OVER);
    ask_tune = 1;
    wait_tune();
    game_goes_on = ask_continue();
    if (game_goes_on)
        return;
    box(0, 0, 0, 192, 0);
    heading();
    text_at(0, 0x48, TEXT(T_OVER));
    copyright();
    fire_or_wait(200);
}

/* The words at the sides go through the colours, up and down. */
static void ending(void)
{
    uint8_t c = 1, up = 1;

    ask_tune = 0;
    text_at(3, 8, TEXT(T_DONE));
    heading();
    finished(64, 100, PIC_MESSAGE_HEADING);
    text_tall = 1;
    text_at(0, 0x28, TEXT(T_STORY));
    wait_no_key();
    text_one_colour = 1;
    while (!fire_or_wait(4)) {
        c += up ? 1 : -1;
        if (c == 1 || c == 7)
            up = !up;
        text_colour = c;
        text_at(3, 8, TEXT(T_DONE));
    }
    text_one_colour = 0;
    ask_tune = SILENCE;
}

/* The lift asks for the number that is missing in a series. */
static void lift_code(void)
{
    const uint8_t *row = code_view;
    uint8_t i, n, letter, answer = 0, digits, port, mask, x, gap = 0;

    sides();
    text_at(3, 0x18, TEXT(T_NUMBER));
    text_colour = 0x47;
    x = (row[1] & 31) << 3;
    for (i = 0; i != 4; ++i, x += 16) {     /* a number of two digits takes one column more */
        text_x = x;
        text_y = 0x60;
        n = row[2 + i];
        if (n == 0xFF) {
            text_char('?');
            gap = x;
            if (row[6] >= 10) {
                text_char('?');
                x += 8;
            }
        } else {
            if (n >> 4) {
                text_char('0' + (n >> 4));
                x += 8;
            }
            text_char('0' + (n & 15));
        }
    }
    x = gap;
    digits = row[6] >= 10 ? 2 : 1;
    for (i = 0; i != digits; ++i) {
        do {
            wait_no_key();
            do
                n = key_down(&port, &mask);
            while (n == 0xFF);
            letter = key_letter(n);
        } while (letter < '0' || letter > '9');
        text_x = x + 8 * i;
        text_y = 0x60;
        text_char(letter);
        answer = 10 * answer + (letter - '0');
    }
    code_given = answer;
    i = answer == row[6];
    if (!i)
        ask_effect = 7;
    text_colour = 0x42;
    for (n = 0; n != 25; ++n) {
        text_colour ^= 5;
        text_at(i ? 8 : 9, 0x40, TEXT(i ? T_RIGHT : T_WRONG));
        wait_frames(4);
    }
}

/* The line that sends him to a switch blinks. */
static void no_lift(void)
{
    uint8_t i;

    sides();
    heading();
    text_at(9, 0x28, TEXT(T_NO_LIFT));
    for (i = 0; i != 32; ++i) {
        text_colour = (i & 1) ? 0x42 : 0x00;
        text_at(7, 0x58, TEXT(T_LOCATE));
        if (fire_or_wait(8))
            return;
    }
}

/* `message` is an M_* of game.h. */
void *message_show(void)
{
    panel_screen();
    switch (message) {
    case M_ORDERS: orders(); break;
    case M_WON: won(); break;
    case M_LOST: lost(0); break;
    case M_LATE: lost(1); break;
    case M_ENDING: ending(); break;
    case M_CODE: lift_code(); break;
    case M_NO_LIFT: no_lift(); break;
    case M_WARM:
        sides();
        heading();
        text_at(6, 0x38, TEXT(T_WARM));
        while (!fire_or_wait(200))
            ;
        break;
    }
    return 0;
}

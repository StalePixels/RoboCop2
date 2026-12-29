/* The menu, the keys, and the score table. */
#include <string.h>

#include "mem/mem.h"
#include "spooge.h"
#include "front.h"

#define ORIG_0      52
#define MOVED(a)    (0x0A00U + ((a) - 0xF780U))     /* what the original moves to F780 */

#define T_RIGHTS    0x64E1U
#define T_MENU      0x65E8U
#define T_CREDITS   MOVED(0xFF1CU)      /* in bank 0 */
#define T_MOVE      MOVED(0xFED2U)
#define T_KEY       0x66D2U             /* names of the keys with no letter, 4 each */
#define SCORES      0x6507U             /* 16 rows of name (8), score (4) */
#define KEY_SETS    0x5B00U             /* 5 or 6 of port and mask, for each choice */

/* A text of bank 0 goes through `scratch`. */
static void text_low(uint8_t x, uint8_t y, uint16_t from)
{
    uint8_t i;

    for (i = 0; i != 200; ++i)
        scratch[i] = peek(ORIG_0, from + i);
    scratch[200] = 0xFF;
    text_at(x, y, scratch);
}

static void controls(uint16_t set, uint8_t stick)
{
    const uint8_t *from = TEXT(set);
    uint8_t i;

    for (i = 0; i != 5; ++i) {
        control[2 * i] = *from++;
        control[2 * i + 1] = *from++;
    }
    control[10] = TEXT(KEY_SETS)[10];   /* the pause key is the same in all */
    control[11] = TEXT(KEY_SETS)[11];
    use_stick = stick;
}

static void define_keys(void)
{
    uint8_t *to = (uint8_t *)KEY_SETS;
    uint8_t i, k, n, port, mask, letter;

    box(0, 40, 0, 144, 0);
    text_low(0, 0x28, T_MOVE);
    text_tall = 1;
    for (i = 0; i != 6; ++i) {
        for (;;) {
            wait_no_key();
            do
                n = key_down(&port, &mask);
            while (n == 0xFF);
            for (k = 0; k != i; ++k)
                if (to[2 * k] == port && to[2 * k + 1] == mask)
                    break;
            if (k == i)
                break;                  /* no other move has it */
        }
        to[2 * i] = port;
        to[2 * i + 1] = mask;
        text_x = 160;
        text_y = 0x48 + 8 * i;
        letter = key_letter(n);
        if (letter < 3)
            text_go(TEXT(T_KEY) + 4 * letter);
        else
            text_char(letter);
    }
    wait_frames(64);
}

static void show_scores(void)
{
    const uint8_t *row = TEXT(SCORES);
    uint8_t i, k;

    box(0, 32, 0, 152, 0);
    text_tall = 1;
    for (i = 0; i != 16; ++i) {
        text_x = 56;
        text_y = 40 + 8 * i;
        text_colour = 0x46;
        for (k = 0; k != 8; ++k)
            text_char(row[k]);
        text_x += 16;
        text_colour = 0x42;
        for (k = 0; k != 4; ++k)
            text_bcd(row[8 + k]);
        row += 12;
    }
}

/* A new score goes into its place, and the player writes a name. */
static void new_score(void)
{
    uint8_t *row = (uint8_t *)SCORES;
    uint8_t i, k, n, port, mask, letter;

    for (i = 0; i != 16; ++i, row += 12) {
        k = memcmp(score, row + 8, 4) > 0;
        if (k)
            break;
    }
    if (i == 16)
        return;
    for (k = 15; k != i; --k)
        memcpy((uint8_t *)SCORES + 12 * (uint16_t)k, (uint8_t *)SCORES + 12 * (uint16_t)(k - 1), 12);
    memcpy(row + 8, score, 4);
    memset(row, '-', 8);
    show_scores();
    text_colour = 0x47;
    for (k = 0; k != 8; ++k) {
        for (;;) {
            wait_no_key();
            do
                n = key_down(&port, &mask);
            while (n == 0xFF);
            letter = key_letter(n);
            if (letter == 2)
                letter = ' ';
            if (letter > 2)
                break;
            if (letter == 0 && k) {     /* CAPS SHIFT takes one back */
                --k;
                row[k] = '-';
                text_x = 56 + 8 * k;
                text_y = 40 + 8 * i;
                text_char('-');
            }
        }
        row[k] = letter;
        text_x = 56 + 8 * k;
        text_y = 40 + 8 * i;
        text_char(letter);
    }
    wait_no_key();
}

/* The menu until a game starts. */
void *menu_run(void)
{
    uint16_t left;
    uint8_t port, mask, n, scores = 0, tune = NO_SOUND;

    screen_open();
    if (!control[0])
        controls(KEY_SETS, 0);
    heading();
    text_at(0, 0xB8, TEXT(T_RIGHTS));
    if (game_over) {                    /* a game has ended */
        game_over = 0;
        ask_tune = tune = 2;
        new_score();
        scores = 1;
    }
    for (;;) {
        if (scores) {
            show_scores();
            wait_frames(50);
        } else {
            if (tune != 0)
                ask_tune = tune = 0;
            box(0, 32, 0, 144, 0);
            text_low(0, 0x98, T_CREDITS);
            text_at(5, 0x38, TEXT(T_MENU));
        }
        wait_no_key();
        for (left = 1000; left; --left) {
            wait_frames(1);
            n = key_down(&port, &mask);
            if (n == 0xFF)
                continue;
            if (scores)
                break;
            if (port == 0xF7 && mask != 0x10) {
                n = mask == 1 ? 0 : mask == 2 ? 1 : mask == 4 ? 2 : 3;
                controls(KEY_SETS + (n ? 2 + 10 * (uint16_t)n : 0), n == 3);
                ask_tune = SILENCE;
                return 0;
            }
            if (port == 0xF7) {
                define_keys();
                break;
            }
            if (port == 0xEF && mask == 0x10) {
                left = 0;
                break;
            }
        }
        if (left && !scores)
            continue;                   /* the keys are new: the menu again */
        scores ^= 1;
    }
}

/* The original's texts, printed from the player's file. Codes in a text: 0 colour, 1 columns to
 * the right, 2 row and column, 3 in the middle, 4 height, 5 next line, 6 clear, 7 none,
 * 8 speed. The last character has bit 7. 0xFF ends a text too (docs/map.md, "Texts"). */
#include "front.h"

#define FONT        0x5E00U             /* from the space on */

uint8_t text_x, text_y, text_colour, text_tall = 1;
uint8_t text_slow, text_one_colour;
static uint8_t start_x, start_y;

void text_char(uint8_t c)
{
    const uint8_t *from = TEXT(FONT) + 8 * (uint16_t)((c & 0x7F) - ' ');
    uint8_t r, k, y = text_y, ink = zx_colour(text_colour, 1), paper = zx_colour(text_colour, 0);

    for (r = 0; r != 7; ++r, ++from)
        for (k = 0; k != text_tall; ++k)
            eight_pixels(text_x, y++, *from, ink, paper);
    text_x += 8;
}

void text_bcd(uint8_t v)
{
    text_char('0' + (v >> 4));
    text_char('0' + (v & 15));
}

void text_number(uint16_t v, uint8_t digits)
{
    static const uint16_t tens[5] = { 1, 10, 100, 1000, 10000 };
    uint8_t d;

    while (digits) {
        --digits;
        for (d = '0'; v >= tens[digits] && d != '9'; ++d)
            v -= tens[digits];
        text_char(d);
    }
}

static void go_to(uint8_t x, uint8_t y)
{
    start_x = x;
    start_y = y;
    text_x = x << 3;
    text_y = y;
}

void text_go(const uint8_t *t)
{
    const uint8_t *p;
    uint8_t c, n;

    for (;;) {
        c = *t++;
        switch (c) {
        case 0xFF: return;
        case 0:
            if (!text_one_colour)
                text_colour = *t;
            ++t;
            break;
        case 1: text_x += *t++ << 3; break;
        case 2: go_to(t[0], t[1]); t += 2; break;
        case 3:
            n = 0;
            for (p = t; !(*p & 0x80) && *p >= ' '; ++p)
                ++n;
            go_to((uint8_t)(32 - n) >> 1, start_y);
            break;
        case 4: text_tall = *t++; break;
        case 5: go_to(start_x, start_y + (text_tall << 3)); break;
        case 6: box(0, 0, 0, 192, 0); break;
        case 7: break;
        case 8: text_slow = *t++; break;
        default:
            text_char(c);
            if (c & 0x80)
                return;
            if (text_slow)
                fire_or_wait(text_slow);
        }
    }
}

void text_at(uint8_t x, uint8_t y, const uint8_t *text)
{
    go_to(x, y);
    text_go(text);
}

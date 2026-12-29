/* The panel below the screens of bank front, with the values in it, and the borders at the
 * sides. The places are those of the original (docs/map.md, "The panel"). */
#include <string.h>

#include "../disk/pics.h"
#include "front.h"

#define HEAD        0x5B71U             /* a life, 16 x 15 */
#define SIDES       0x5CA0U             /* the left and the right border, 16 x 16 */
#define COPYRIGHT   0x64E1U

static uint8_t had[16];                 /* clock, score, lives as they are on each screen */

uint8_t clock_colour;
static uint8_t had_colour;

/* 1 when v is not the value on the screen, which is then taken over */
static uint8_t changed(uint8_t *was, uint8_t v)
{
    if (*was == v)
        return 0;
    *was = v;
    return 1;
}

static void digits(uint8_t x, uint8_t y, uint8_t bcd)
{
    text_x = x;
    text_y = y;
    text_bcd(bcd);
}

static void heads(void)
{
    const uint8_t *from;
    uint8_t i, r, c;

    for (i = 0; i != 3; ++i) {
        from = TEXT(HEAD);
        for (r = 0; r != 15; ++r)
            for (c = 0; c != 16; c += 8, ++from)
                eight_pixels(176 + 16 * i + c, 136 + r, i < lives ? *from : 0, r < 8 ? 0x5F : 0x36, 0);
    }
}

/* What has changed. The next text sets its own place, colour and height. */
void panel_values(void)
{
    uint8_t *was = had;
    uint8_t i, v;

    if (draw_page != PAGE_WORLD)
        was += 8;
    text_tall = 2;
    text_colour = clock_colour;
    if (changed(&had_colour, clock_colour))
        memset(was, 0xFF, 3);
    for (i = 0; i != 3; ++i, ++was) {
        v = play.clock[i];
        if (changed(was, v)) {
            text_x = i ? 120 + 8 * i : 112;
            text_y = 144;
            text_char(v);
        }
    }
    text_tall = 1;
    text_colour = 0x47;
    for (i = 0; i != 4; ++i, ++was) {
        v = score[i];
        if (changed(was, v))
            digits(168 + 16 * i, 160, v);
    }
    if (changed(was, lives))
        heads();
}

void panel_twin(void)
{
    memcpy(had + 8, had, 8);
}

/* A black screen with the panel. */
void panel_screen(void)
{
    screen_open();
    finished(0, 128, PIC_PANEL_PANEL);
    memset(had, 0xFF, sizeof had);
    clock_colour = 0x46;
    panel_values();
    digits(40, 145, ammo[1]);
    digits(64, 145, ammo[3]);
    digits(40, 160, arrests);
}

void heading(void)
{
    finished(64, 2, PIC_MESSAGE_HEADING);
}

void copyright(void)
{
    text_at(0, 0xB8, TEXT(COPYRIGHT));
}

void sides(void)
{
    const uint8_t *from;
    uint8_t y;

    for (y = 0; y != 128; ++y) {
        from = TEXT(SIDES) + ((y & 15) << 1);
        eight_pixels(0, y, from[0], 0x03, 0);
        eight_pixels(8, y, from[1], 0x03, 0);
        eight_pixels(240, y, from[32], 0x03, 0);
        eight_pixels(248, y, from[33], 0x03, 0);
    }
}
